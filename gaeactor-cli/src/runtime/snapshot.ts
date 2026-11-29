import fs from "node:fs";

import type { AppConfig } from "../config/env.js";
import type { HubBaseUrlResolver } from "../hub/endpoint-resolver.js";
import type { RuntimeStateStore, StoredCommandAck } from "./store.js";

type RuntimeSnapshotServiceOptions = {
  config: AppConfig;
  hubBaseUrlResolver?: HubBaseUrlResolver;
  stateStore: RuntimeStateStore;
};

async function safeReadJson(response: Response): Promise<unknown> {
  const text = await response.text();
  if (!text) {
    return {};
  }

  try {
    return JSON.parse(text);
  } catch {
    return { raw: text };
  }
}

function asObject(value: unknown): Record<string, unknown> | null {
  return value && typeof value === "object" && !Array.isArray(value)
    ? (value as Record<string, unknown>)
    : null;
}

function asArray(value: unknown): unknown[] {
  return Array.isArray(value) ? value : [];
}

function asString(value: unknown): string | undefined {
  return typeof value === "string" && value.length > 0 ? value : undefined;
}

function asNumber(value: unknown): number | undefined {
  const parsed =
    typeof value === "number"
      ? value
      : typeof value === "string"
        ? Number(value)
        : Number.NaN;
  return Number.isFinite(parsed) ? parsed : undefined;
}

function truncateText(value: string, maxLength = 160): string {
  if (value.length <= maxLength) {
    return value;
  }
  return `${value.slice(0, maxLength - 1)}…`;
}

function parseEmbeddedJson(value: unknown): Record<string, unknown> {
  if (typeof value === "string") {
    try {
      const parsed = JSON.parse(value) as unknown;
      return asObject(parsed) ?? {};
    } catch {
      return {};
    }
  }

  return asObject(value) ?? {};
}

function firstDefinedString(
  source: Record<string, unknown>,
  keys: string[],
): string | undefined {
  for (const key of keys) {
    const value = asString(source[key]);
    if (value) {
      return value;
    }
  }
  return undefined;
}

function compactStringArray(value: unknown): string[] | undefined {
  const values = asArray(value)
    .map((entry) => asString(entry))
    .filter((entry): entry is string => Boolean(entry));
  return values.length > 0 ? values : undefined;
}

function pickTargetMetadata(item: Record<string, unknown>) {
  const targetName = firstDefinedString(item, [
    "targetName",
    "target_name",
    "aidname",
    "name",
    "label",
  ]);
  const targetType = firstDefinedString(item, [
    "targetType",
    "target_type",
    "aidtype",
    "type",
    "kind",
    "category",
    "modelType",
  ]);
  const handleAgentIds =
    compactStringArray(item.handleAgentIds) ??
    compactStringArray(item.handleagentsId) ??
    compactStringArray(item.weaponIds) ??
    compactStringArray(item.missileIds);

  return {
    ...(targetName ? { targetName } : {}),
    ...(targetType ? { targetType } : {}),
    ...(handleAgentIds ? { handleAgentIds } : {}),
  };
}

function extractParentAgentId(
  item: Record<string, unknown>,
  agentId: string,
): string | undefined {
  const asmParentPath = asString(item.asmParentPath);
  if (!asmParentPath) {
    return undefined;
  }

  const segments = asmParentPath.split("/").filter((entry) => entry.length > 0);
  if (segments.length === 0) {
    return undefined;
  }

  return segments[0] ?? agentId;
}

function extractWaypointKeyword(item: Record<string, unknown>): string | undefined {
  for (const waypoint of asArray(item.waypoints)) {
    const waypointObject = asObject(waypoint);
    if (!waypointObject) {
      continue;
    }
    const keyword = asString(waypointObject.wpsKeyword);
    if (keyword) {
      return keyword;
    }
  }

  return undefined;
}

function extractWaypointPosition(
  item: Record<string, unknown>,
): Record<string, number> | undefined {
  for (const waypoint of asArray(item.waypoints)) {
    const waypointObject = asObject(waypoint);
    if (!waypointObject) {
      continue;
    }
    for (const wpsEntry of asArray(waypointObject.wps)) {
      const wpsObject = asObject(wpsEntry);
      if (!wpsObject) {
        continue;
      }
      const wpsCore = asArray(wpsObject.wpsCore);
      const lon = asNumber(wpsCore[0]);
      const lat = asNumber(wpsCore[1]);
      const hgt = asNumber(wpsCore[2]);
      if (
        lon !== undefined &&
        lat !== undefined &&
        hgt !== undefined
      ) {
        return { lon, lat, hgt };
      }
    }
  }

  return undefined;
}

function inferPlatformRole(
  item: Record<string, unknown>,
  childCount = 0,
): string | undefined {
  const label = asString(item.agentLabel)?.toLowerCase();
  const waypointKeyword = extractWaypointKeyword(item)?.toLowerCase();
  if (
    label === "swe" ||
    (label === "awc" && waypointKeyword !== "evtol_route0" && childCount > 0)
  ) {
    return "strike_platform";
  }
  if (label === "uyk") {
    return "mounted_asset";
  }
  if (label === "ucf" || waypointKeyword === "route0") {
    return "ground_target";
  }
  return undefined;
}

function platformAgentId(platform: Record<string, unknown>): string | undefined {
  return asString(platform.agentId) ?? asString(platform.id);
}

export function mergeLiveRuntimeState(
  platforms: Record<string, unknown>[],
  runtimePayload: unknown,
): Record<string, unknown>[] {
  const payload = asObject(runtimePayload);
  const runtimeByAgentId = new Map<string, Record<string, unknown>>();

  for (const value of asArray(payload?.agents)) {
    const runtimeAgent = asObject(value);
    const agentId = runtimeAgent ? asString(runtimeAgent.agentId) : undefined;
    const position = runtimeAgent ? asObject(runtimeAgent.position) : null;
    const lon = asNumber(position?.lon);
    const lat = asNumber(position?.lat);
    const hgt = asNumber(position?.alt) ?? asNumber(position?.hgt);
    if (!runtimeAgent || !agentId || lon === undefined || lat === undefined || hgt === undefined) {
      continue;
    }
    runtimeByAgentId.set(agentId, runtimeAgent);
  }

  return platforms.map((platform) => {
    const agentId = platformAgentId(platform);
    const runtimeAgent = agentId ? runtimeByAgentId.get(agentId) : undefined;
    if (!runtimeAgent) {
      return {
        ...platform,
        stateSource: "loaded_initial",
      };
    }

    const runtimePosition = asObject(runtimeAgent.position)!;
    const lon = asNumber(runtimePosition.lon)!;
    const lat = asNumber(runtimePosition.lat)!;
    const hgt = asNumber(runtimePosition.alt) ?? asNumber(runtimePosition.hgt)!;
    const ref = asNumber(runtimePosition.ref);
    const runtimeAttitude = asObject(runtimeAgent.attitude);
    const roll = asNumber(runtimeAttitude?.roll);
    const pitch = asNumber(runtimeAttitude?.pitch);
    const yaw = asNumber(runtimeAttitude?.yaw);
    const hasCompleteAttitude =
      roll !== undefined && pitch !== undefined && yaw !== undefined;
    const speed = asNumber(runtimeAgent.speed);
    const ncycles = asNumber(runtimeAgent.ncycles);
    const status = asString(runtimeAgent.status);

    return {
      ...platform,
      position: {
        lon,
        lat,
        hgt,
        ...(ref !== undefined ? { ref } : {}),
      },
      ...(hasCompleteAttitude
        ? { attitude: { roll, pitch, yaw }, azimuth: yaw }
        : {}),
      ...(speed !== undefined ? { speed } : {}),
      ...(ncycles !== undefined ? { ncycles } : {}),
      ...(status ? { status } : {}),
      stateSource: "engine_runtime",
    };
  });
}

function sourcePlatformScore(platform: Record<string, unknown> | undefined): number {
  if (!platform) {
    return 0;
  }

  const label = asString(platform.label)?.toLowerCase();
  const role = asString(platform.role)?.toLowerCase() ?? "";
  const waypointKeyword = asString(platform.waypointKeyword)?.toLowerCase() ?? "";
  const childCount = asNumber(platform.childCount) ?? 0;
  let score = 0;

  if (role.includes("strike")) {
    score += 80;
  }
  if (label === "swe" || label === "awc") {
    score += 30;
  }
  if (waypointKeyword === "routekj") {
    score += 20;
  }
  if (waypointKeyword === "evtol_route0") {
    score -= 20;
  }
  if (label === "uyk" || label === "ucf" || role.includes("ground")) {
    score -= 60;
  }
  score += Math.min(childCount, 8) * 6;

  return score;
}

function targetPlatformType(platform: Record<string, unknown> | undefined): string | undefined {
  if (!platform) {
    return undefined;
  }
  const role = asString(platform.role);
  if (role) {
    return role;
  }
  const label = asString(platform.label)?.toLowerCase();
  if (label === "awc") {
    return "air_platform";
  }
  if (label === "uyk") {
    return "mounted_asset";
  }
  if (label === "ucf") {
    return "ground_target";
  }
  return undefined;
}

type RuntimeIntelligence = {
  tracks: Record<string, unknown>[];
  targets: Record<string, unknown>[];
  resourceState: Record<string, unknown>[];
  recentEvents: Record<string, unknown>[];
};

export class RuntimeSnapshotService {
  constructor(private readonly options: RuntimeSnapshotServiceOptions) {}

  async getSnapshot(recordSig: string, view: "compact" | "full") {
    const tickTime = Date.now() / 1000;
    const commandAcks = this.options.stateStore.getCommandAcks(recordSig);
    const platforms = this.applyCommandAckProjection(
      await this.fetchPlatforms(),
      commandAcks,
    );
    const [recentBackendEvents, runtimeIntelligence, health, engineClock] =
      await Promise.all([
        this.fetchRecentBackendEvents(view),
        this.fetchRuntimeIntelligence(recordSig, platforms, view),
        this.fetchHealth(),
        this.fetchEngineClock(),
      ]);

    const stateEvents = this.options.stateStore
      .getRecentEvents(recordSig)
      .map((event) => ({
        eventType: event.type,
        eventId: event.eventId,
        simTime: event.simTime,
        summary:
          view === "compact"
            ? JSON.stringify(this.compactEventPayload(event.payload))
            : JSON.stringify(event.payload),
      }));

    return {
      recordSig,
      sessionId: recordSig,
      schemaVersion: "v1",
      snapshotRef: engineClock
        ? `engine:${engineClock.engineInstanceId ?? "unknown"}:${engineClock.simulationTime}`
        : `unavailable:${recordSig}`,
      snapshotHash: engineClock
        ? `sha256:${recordSig}:${engineClock.engineInstanceId ?? "unknown"}:${engineClock.simulationTime}`
        : `unavailable:${recordSig}`,
      tickTime,
      simTime: engineClock?.simulationTime ?? 0,
      ...(engineClock ? { simulationTime: engineClock.simulationTime, engineInstanceId: engineClock.engineInstanceId,
        observedAtWallTimeMs: Date.now(), observationSource: "engine" } : { observationSource: "unavailable" }),
      stepFreq: 1,
      view,
      platforms,
      tracks: runtimeIntelligence.tracks,
      targets: runtimeIntelligence.targets,
      formations: [],
      resourceState: runtimeIntelligence.resourceState,
      recentEvents: [
        ...recentBackendEvents,
        ...runtimeIntelligence.recentEvents,
        ...stateEvents,
      ].slice(-20),
      commandAcks:
        view === "compact"
          ? commandAcks.map((ack) => this.compactCommandAck(ack))
          : commandAcks,
      health,
    };
  }

  private async fetchEngineClock(): Promise<{ simulationTime: number; engineInstanceId?: string } | undefined> {
    const hubBaseUrl = this.hubBaseUrl();
    if (!hubBaseUrl) return undefined;
    try {
      const response = await fetch(new URL("/RuntimeCapabilities", hubBaseUrl), {
        signal: AbortSignal.timeout(this.options.config.hubTimeoutMs),
      });
      if (!response.ok) return undefined;
      const root = asObject(await safeReadJson(response)) ?? {};
      const payload = asObject(root.data) ?? root;
      const simulationTime = asNumber(payload.simulationTime);
      if (simulationTime === undefined) return undefined;
      return { simulationTime, engineInstanceId: asString(payload.engineBootId) };
    } catch {
      return undefined;
    }
  }

  private applyCommandAckProjection(
    platforms: Record<string, unknown>[],
    commandAcks: StoredCommandAck[],
  ): Record<string, unknown>[] {
    if (platforms.length === 0 || commandAcks.length === 0) {
      return platforms;
    }

    const projected: Record<string, unknown>[] = platforms.map((platform) => ({
      ...platform,
      ...(platform.position &&
      typeof platform.position === "object" &&
      !Array.isArray(platform.position)
        ? {
            position: {
              ...(platform.position as Record<string, unknown>),
            },
          }
        : {}),
    }));
    const platformById = new Map(
      projected
        .map((platform) => {
          const agentId = asString(platform.agentId);
          return agentId ? ([agentId, platform] as const) : null;
        })
        .filter((entry): entry is readonly [string, Record<string, unknown>] =>
          Boolean(entry),
        ),
    );

    for (const ack of commandAcks) {
      if (
        ack.status !== "APPLIED" ||
        ack.policy.allowed !== true ||
        ack.commandName !== "world.entity.command.action"
      ) {
        continue;
      }

      const agentId = asString(ack.agentId);
      const action = asString(ack.action);
      if (!agentId || !action) {
        continue;
      }

      const platform = platformById.get(agentId);
      if (!platform) {
        continue;
      }

      platform.lastCommandAction = action;
      platform.lastCommandTimestamp = ack.timestamp;
      platform.stateSource = "loaded+command_ack";

      if (action === "Heading") {
        const heading = asNumber(ack.params?.heading);
        if (heading !== undefined) {
          platform.azimuth = heading;
          platform.commandedHeading = heading;
        }
        continue;
      }

      if (action === "Speed") {
        const speed =
          asNumber(ack.params?.speed) ?? asNumber(ack.params?.value);
        if (speed !== undefined) {
          platform.speed = speed;
          platform.commandedSpeed = speed;
        }
        continue;
      }

      if (action === "Height") {
        const height =
          asNumber(ack.params?.height) ?? asNumber(ack.params?.hgt);
        if (height !== undefined) {
          platform.commandedHeight = height;
          const position = asObject(platform.position);
          if (position) {
            position.hgt = height;
            platform.position = position;
          }
        }
      }
    }

    return projected;
  }

  private async fetchRuntimeIntelligence(
    recordSig: string,
    platforms: Record<string, unknown>[],
    view: "compact" | "full",
  ): Promise<RuntimeIntelligence> {
    if (!this.options.config.coreBaseUrl) {
      return {
        tracks: [],
        targets: [],
        resourceState: [],
        recentEvents: [],
      };
    }

    try {
      const agentIds = platforms
        .map((platform) => asString(platform.agentId))
        .filter((value): value is string => Boolean(value));
      const platformById = new Map(
        platforms
          .map((platform) => {
            const agentId = platformAgentId(platform);
            return agentId ? ([agentId, platform] as const) : null;
          })
          .filter((entry): entry is readonly [string, Record<string, unknown>] =>
            Boolean(entry),
          ),
      );
      const mountedAssetsByParent = new Map<string, string[]>();
      for (const platform of platforms) {
        const agentId = platformAgentId(platform);
        const parentAgentId = asString(platform.parentAgentId);
        const role = asString(platform.role);
        if (
          agentId &&
          parentAgentId &&
          parentAgentId !== agentId &&
          role === "mounted_asset"
        ) {
          const mountedAssets = mountedAssetsByParent.get(parentAgentId) ?? [];
          mountedAssets.push(agentId);
          mountedAssetsByParent.set(parentAgentId, mountedAssets);
        }
      }

      if (agentIds.length === 0) {
        return {
          tracks: [],
          targets: [],
          resourceState: [],
          recentEvents: [],
        };
      }

      const targetMap = new Map<string, Record<string, unknown>>();
      const trackMap = new Map<string, Record<string, unknown>>();
      const recentEvents: Record<string, unknown>[] = [];
      const resourceState: Record<string, unknown>[] = [];

      for (const agentId of agentIds) {
        const response = await this.fetchCoreJson("/SensingAgentQueryRunning", {
          agentsId: [agentId],
          recordSig,
        });
        const root = parseEmbeddedJson(asObject(response)?.data ?? response);
        const sensingInfos = asArray(root.sensingInfos);
        if (sensingInfos.length === 0) {
          continue;
        }

        resourceState.push({
          agentId,
          sensingInfoCount: sensingInfos.length,
          source: "SensingAgentQueryRunning",
        });

        for (const sensingInfo of sensingInfos) {
          const sensingInfoObject = asObject(sensingInfo) ?? {};
          const modsigAids = asArray(sensingInfoObject.modsigaids);
          for (const modsigAid of modsigAids) {
            const modsigAidObject = asObject(modsigAid) ?? {};
            const aidInfos = asArray(modsigAidObject.aidinfos);
            for (const aidInfo of aidInfos) {
              const item = asObject(aidInfo) ?? {};
              const targetId =
                asString(item.agnt_aid) ??
                asString(item.targetId) ??
                asString(item.aid);
              const sourceAgentId =
                asString(item.agnt_bid) ??
                asString(item.sourceAgentId) ??
                asString(item.bid) ??
                agentId;
              if (!targetId) {
                continue;
              }
              const metadata = pickTargetMetadata(item);
              const sourcePlatform = platformById.get(sourceAgentId);
              const targetPlatform = platformById.get(targetId);
              const handleAgentIds =
                metadata.handleAgentIds ??
                mountedAssetsByParent.get(sourceAgentId);
              const targetName =
                asString(metadata.targetName) ??
                asString(targetPlatform?.name) ??
                asString(targetPlatform?.label);
              const targetType =
                asString(metadata.targetType) ??
                targetPlatformType(targetPlatform);
              const enrichedMetadata = {
                ...metadata,
                ...(targetName ? { targetName } : {}),
                ...(targetType ? { targetType } : {}),
                ...(handleAgentIds && handleAgentIds.length > 0
                  ? { handleAgentIds }
                  : {}),
              };

              const target = {
                targetId,
                id: targetId,
                agentId: targetId,
                sourceAgentId,
                sourceScore: sourcePlatformScore(sourcePlatform),
                distance: asNumber(item.distab),
                lon: asNumber(item.alon),
                lat: asNumber(item.alat),
                height: asNumber(item.ahgt),
                ownLon: asNumber(item.blon),
                ownLat: asNumber(item.blat),
                ownHeight: asNumber(item.bhgt),
                ...enrichedMetadata,
                ...(view === "full" ? { raw: item } : {}),
              };
              const existingTarget = targetMap.get(targetId);
              if (
                !existingTarget ||
                sourcePlatformScore(sourcePlatform) >
                  (asNumber(existingTarget.sourceScore) ?? 0)
              ) {
                targetMap.set(targetId, target);
              }

              const trackKey = `${sourceAgentId}:${targetId}`;
              trackMap.set(trackKey, {
                trackId: trackKey,
                targetId,
                sourceAgentId,
                sourceScore: sourcePlatformScore(sourcePlatform),
                distance: asNumber(item.distab),
                lon: asNumber(item.alon),
                lat: asNumber(item.alat),
                height: asNumber(item.ahgt),
                ...enrichedMetadata,
                ...(view === "full" ? { raw: item } : {}),
              });

              recentEvents.push({
                eventType: "target_detected",
                eventId: trackKey,
                // Sensing responses currently carry no event timestamp. Do not
                // manufacture simulation truth from the host wall clock.
                simTime: 0,
                sourceAgentId,
                targetId,
                sourceScore: sourcePlatformScore(sourcePlatform),
                ...enrichedMetadata,
                summary: JSON.stringify({
                  distance: asNumber(item.distab),
                  lon: asNumber(item.alon),
                  lat: asNumber(item.alat),
                  height: asNumber(item.ahgt),
                  ...enrichedMetadata,
                }),
              });
            }
          }
        }
      }

      return {
        tracks: [...trackMap.values()],
        targets: [...targetMap.values()],
        resourceState,
        recentEvents: recentEvents.slice(-20),
      };
    } catch {
      return {
        tracks: [],
        targets: [],
        resourceState: [],
        recentEvents: [],
      };
    }
  }

  private async fetchPlatforms(): Promise<Record<string, unknown>[]> {
    const hubBaseUrl = this.hubBaseUrl();
    if (!hubBaseUrl) {
      return [];
    }

    try {
      const [response, agentInfosResponse, runtimeStateResponse] = await Promise.all([
        fetch(new URL("/AgentLoadedInstances", hubBaseUrl)),
        fetch(new URL("/AgentLoadedInfos", hubBaseUrl)).catch(() => undefined),
        fetch(new URL("/AgentRuntimeState", hubBaseUrl)).catch(() => undefined),
      ]);
      if (!response.ok) {
        return [];
      }
      const payload = (await safeReadJson(response)) as {
        agentsId?: string[];
        patternAgents?: unknown[];
      };
      const patternAgents = asArray(payload.patternAgents)
        .map((item) => asObject(item))
        .filter((item): item is Record<string, unknown> => Boolean(item));
      const patternAgentById = new Map(
        patternAgents
          .map((item) => {
            const agentId = asString(item.agentId);
            return agentId ? ([agentId, item] as const) : null;
          })
          .filter((entry): entry is readonly [string, Record<string, unknown>] =>
            Boolean(entry),
          ),
      );
      const agentInfosPayload = agentInfosResponse?.ok
        ? asObject(await safeReadJson(agentInfosResponse))
        : null;
      const loadedAgentById = new Map(
        asArray(agentInfosPayload?.loadedagents)
          .map((entry) => asObject(entry))
          .map((entry) => {
            const patternData = entry ? asObject(entry.patternData) : null;
            const agentId = patternData ? asString(patternData.agentId) : undefined;
            return entry && agentId ? ([agentId, entry] as const) : null;
          })
          .filter((entry): entry is readonly [string, Record<string, unknown>] =>
            Boolean(entry),
          ),
      );
      const runtimeStatePayload = runtimeStateResponse?.ok
        ? await safeReadJson(runtimeStateResponse)
        : null;
      const childCountByParent = new Map<string, number>();
      for (const item of patternAgents) {
        const agentId = asString(item.agentId);
        if (!agentId) {
          continue;
        }
        const parentAgentId = extractParentAgentId(item, agentId);
        if (!parentAgentId || parentAgentId === agentId) {
          continue;
        }
        childCountByParent.set(
          parentAgentId,
          (childCountByParent.get(parentAgentId) ?? 0) + 1,
        );
      }

      const platforms = (payload.agentsId ?? []).map((agentId) => {
        const loadedAgent = loadedAgentById.get(agentId);
        const loadedPattern = loadedAgent ? asObject(loadedAgent.patternData) : null;
        const agentData = loadedAgent ? asObject(loadedAgent.agentData) : null;
        const patternAgent = patternAgentById.get(agentId) ?? loadedPattern ?? undefined;
        const parentAgentId = patternAgent
          ? extractParentAgentId(patternAgent, agentId)
          : undefined;
        const position = patternAgent
          ? extractWaypointPosition(patternAgent)
          : undefined;
        const label = patternAgent ? asString(patternAgent.agentLabel) : undefined;
        const agentKey = patternAgent ? asString(patternAgent.agentKey) : undefined;
        const instanceName = patternAgent ? asString(patternAgent.instanceName) : undefined;
        const agentInstId = (patternAgent ? asString(patternAgent.agentInstId) : undefined) ??
          (agentData ? asString(agentData.entitySignature) : undefined);
        const agentEntityId = patternAgent ? asString(patternAgent.agentEntityId) : undefined;
        const agentName = agentData ? asString(agentData.agentName) : undefined;
        const agentNameI18n = agentData ? asString(agentData.agentNameI18n) : undefined;
        const agentKeyword = agentData ? asString(agentData.agentKeyword) : undefined;
        const engineAgentType = agentData ? asString(agentData.agentType) : undefined;
        const agentType = agentKeyword ?? engineAgentType;
        const actions = asArray(agentData?.axns)
          .map((action) => asObject(action))
          .filter((action): action is Record<string, unknown> => Boolean(action))
          .map((action) => ({
            ...action,
            source: "AgentLoadedInfos.agentData.axns",
            poiCmd: false,
            dispatchKind: "agent_command",
          }));
        const iffcode = patternAgent ? asString(patternAgent.iffcode) : undefined;
        const waypointKeyword = patternAgent
          ? extractWaypointKeyword(patternAgent)
          : undefined;
        const childCount = childCountByParent.get(agentId);
        const role = patternAgent
          ? inferPlatformRole(patternAgent, childCount ?? 0)
          : undefined;

        return {
          agentId,
          id: agentId,
          status: "loaded",
          ...(label ? { label, name: label } : {}),
          ...(instanceName ? { instanceName } : {}),
          ...(agentInstId ? { agentInstId, instanceId: agentInstId } : {}),
          ...(agentEntityId ? { agentEntityId } : {}),
          ...(agentName ? { agentName } : {}),
          ...(agentNameI18n ? { agentNameI18n, displayName: agentNameI18n } : {}),
          ...(agentKeyword ? { agentKeyword } : {}),
          ...(agentType ? { agentType } : {}),
          ...(engineAgentType ? { engineAgentType } : {}),
          ...(actions.length > 0 ? { actions } : {}),
          ...(agentKey ? { agentKey } : {}),
          ...(iffcode ? { iffcode, team: iffcode } : {}),
          ...(parentAgentId ? { parentAgentId } : {}),
          ...(role ? { role } : {}),
          ...(waypointKeyword ? { waypointKeyword } : {}),
          ...(position ? { position } : {}),
          ...(patternAgent && asNumber(patternAgent.azimuth) !== undefined
            ? { azimuth: asNumber(patternAgent.azimuth) }
            : {}),
          ...(patternAgent && asNumber(patternAgent.speed0) !== undefined
            ? { speed: asNumber(patternAgent.speed0) }
            : {}),
          ...(patternAgent && asNumber(patternAgent.ncycles) !== undefined
            ? { ncycles: asNumber(patternAgent.ncycles) }
            : {}),
          ...(typeof childCount === "number" ? { childCount } : {}),
        };
      });
      return mergeLiveRuntimeState(platforms, runtimeStatePayload);
    } catch {
      return [];
    }
  }

  private async fetchCoreJson(
    path: string,
    body: Record<string, unknown>,
  ): Promise<unknown> {
    if (!this.options.config.coreBaseUrl) {
      return {};
    }

    const controller = new AbortController();
    const timer = setTimeout(
      () => controller.abort(),
      this.options.config.coreTimeoutMs,
    );

    try {
      const response = await fetch(
        new URL(path, this.options.config.coreBaseUrl),
        {
          method: "POST",
          headers: {
            "content-type": "application/json",
          },
          body: JSON.stringify(body),
          signal: controller.signal,
        },
      );
      if (!response.ok) {
        return {};
      }
      return await safeReadJson(response);
    } finally {
      clearTimeout(timer);
    }
  }

  private async fetchRecentBackendEvents(
    view: "compact" | "full",
  ): Promise<Record<string, unknown>[]> {
    const hubBaseUrl = this.hubBaseUrl();
    if (!hubBaseUrl) {
      return [];
    }

    try {
      const response = await fetch(
        new URL("/EventsPageQuery", hubBaseUrl),
        {
          method: "POST",
          headers: {
            "content-type": "application/json",
          },
          body: JSON.stringify({
            pageNum: 1,
            agentsPerPage: 10,
          }),
        },
      );
      if (!response.ok) {
        return [];
      }
      const payload = (await safeReadJson(response)) as {
        timelines?: Array<Record<string, unknown>>;
      };

      return (payload.timelines ?? [])
        .flatMap((timeline, timelineIndex) =>
          this.timelineEventRecords(timeline, timelineIndex, view),
        )
        .slice(-20);
    } catch {
      return [];
    }
  }

  private timelineEventRecords(
    timeline: Record<string, unknown>,
    timelineIndex: number,
    view: "compact" | "full",
  ): Record<string, unknown>[] {
    const timelineSourceAgentId =
      asString(timeline.timeEventAgentId) ?? asString(timeline.agentId);
    return asArray(timeline.timeEvents)
      .map((value) => asObject(value) ?? parseEmbeddedJson(value))
      .filter((event) => Object.keys(event).length > 0)
      .filter((event) => !this.isIgnorableTimelineEvent(event))
      .map((event, eventIndex) => {
        const payloads = asArray(event.timeEventPayloads)
          .map((value) => asObject(value) ?? parseEmbeddedJson(value))
          .filter((value) => Object.keys(value).length > 0);
        const eventPayload = payloads[0] ?? asObject(event.payload) ?? {};
        const eventType = firstDefinedString(event, [
          "baseEventType",
          "eventType",
          "event_type",
          "type",
        ]) ?? "timeline_event";
        const eventId = String(
          event.timeEventId ??
            event.eventId ??
            event.id ??
            `${timelineIndex}:${eventIndex}`,
        );
        const sourceAgentId = firstDefinedString(eventPayload, [
          "sourceAgentId",
          "source_agent_id",
          "detectedBy",
          "detected_by",
          "sensorId",
          "sensor_id",
          "agentId",
        ]) ?? firstDefinedString(event, ["sourceAgentId", "agentId"]) ??
          timelineSourceAgentId;
        const targetId = firstDefinedString(eventPayload, [
          "fireSourceId",
          "fire_source_id",
          "targetId",
          "target_id",
          "entityId",
          "entity_id",
        ]) ?? firstDefinedString(event, [
          "fireSourceId",
          "targetId",
          "entityId",
        ]);
        const fireSourceId = firstDefinedString(eventPayload, [
          "fireSourceId",
          "fire_source_id",
        ]) ?? firstDefinedString(event, ["fireSourceId"]);
        const canonicalTargetId = firstDefinedString(eventPayload, [
          "canonicalTargetId",
          "semanticId",
        ]);
        const location = asObject(
          eventPayload.location ??
            eventPayload.position ??
            eventPayload.detectionLocation,
        );
        const simTime = asNumber(
          eventPayload.simTime ?? event.simTime ?? timeline.simTime,
        ) ?? 0;
        const tickId = asNumber(
          eventPayload.tickId ?? event.tickId ?? event.timeEventStart,
        );
        const normalizedPayload = {
          ...eventPayload,
          ...(sourceAgentId
            ? {
                sourceAgentId,
                detectedBy: sourceAgentId,
                sensorId: sourceAgentId,
              }
            : {}),
          ...(targetId ? { targetId, entityId: targetId } : {}),
          ...(fireSourceId ? { fireSourceId } : {}),
          ...(canonicalTargetId
            ? { canonicalTargetId, semanticId: canonicalTargetId }
            : {}),
          ...(location ? { location } : {}),
        };
        const compactPayload = this.compactEventPayload(normalizedPayload);
        const compact = this.compactTimelineEvent(event, normalizedPayload);
        return {
          eventType,
          type: eventType,
          eventId,
          simTime,
          ...(tickId !== undefined ? { tickId } : {}),
          ...(sourceAgentId
            ? {
                sourceAgentId,
                detectedBy: sourceAgentId,
                sensorId: sourceAgentId,
              }
            : {}),
          ...(targetId ? { targetId, entityId: targetId } : {}),
          ...(fireSourceId ? { fireSourceId } : {}),
          ...(canonicalTargetId
            ? { canonicalTargetId, semanticId: canonicalTargetId }
            : {}),
          ...(location ? { location } : {}),
          payload: view === "compact"
            ? compactPayload
            : { ...normalizedPayload, rawTimelineEvent: event },
          summary: JSON.stringify(view === "compact" ? compact : event),
        };
      });
  }

  private isIgnorableTimelineEvent(event: Record<string, unknown>): boolean {
    const eventType = firstDefinedString(event, [
      "baseEventType",
      "eventType",
      "event_type",
      "type",
    ])?.toLowerCase().replace(/[^a-z]/g, "");
    if (eventType !== "absolutetimeoutevent") {
      return false;
    }
    return asArray(event.timeEventPayloads).length === 0 &&
      asArray(event.axnsTimeOut).length === 0 &&
      asArray(event.timeEventDependencies).length === 0;
  }

  private compactTimelineEvent(
    event: Record<string, unknown>,
    payload: Record<string, unknown>,
  ) {
    return {
      eventId: event.timeEventId ?? event.eventId ?? event.id,
      eventType: event.baseEventType ?? event.eventType ?? event.type,
      eventName: typeof event.timeEventName === "string"
        ? truncateText(event.timeEventName, 80)
        : undefined,
      sourceAgentId: payload.sourceAgentId,
      targetId: payload.targetId,
      fireSourceId: payload.fireSourceId,
      location: payload.location,
    };
  }

  private compactEventPayload(payload: Record<string, unknown>) {
    const compact: Record<string, unknown> = {};
    for (const key of [
      "commandId",
      "status",
      "handledBy",
      "eventType",
      "type",
      "tickId",
      "simTime",
      "source",
      "sourceAgentId",
      "detectedBy",
      "sensorId",
      "targetId",
      "entityId",
      "fireSourceId",
      "canonicalTargetId",
      "semanticId",
    ]) {
      const value = payload[key];
      if (
        typeof value === "string" ||
        (typeof value === "number" && Number.isFinite(value))
      ) {
        compact[key] = value;
      }
    }
    if (payload.policy && typeof payload.policy === "object") {
      compact.policy = payload.policy;
    }
    if (payload.location && typeof payload.location === "object") {
      compact.location = payload.location;
    }
    return compact;
  }

  private compactCommandAck(ack: Record<string, unknown>) {
    const compact: Record<string, unknown> = {};
    for (const key of [
      "commandId",
      "status",
      "handledBy",
      "timestamp",
      "commandName",
      "agentId",
      "action",
    ]) {
      const value = ack[key];
      if (
        typeof value === "string" ||
        (typeof value === "number" && Number.isFinite(value))
      ) {
        compact[key] = value;
      }
    }
    if (ack.params && typeof ack.params === "object") {
      compact.params = ack.params;
    }
    if (ack.policy && typeof ack.policy === "object") {
      compact.policy = ack.policy;
    }
    return compact;
  }

  private async fetchHealth() {
    const envSocketReady = fs.existsSync(this.options.config.envSocketPath);
    let hubReady = false;

    const hubBaseUrl = this.hubBaseUrl();
    if (hubBaseUrl) {
      try {
        const response = await fetch(
          new URL("/AgentLoadedInstances", hubBaseUrl),
        );
        hubReady = response.ok;
      } catch {
        hubReady = false;
      }
    }

    return {
      gaeactor: envSocketReady || hubReady ? "ready" : "degraded",
      connectWs: hubReady,
      logWs: hubReady,
      envSocket: envSocketReady,
      hubHttp: hubReady,
    };
  }

  private hubBaseUrl(): string | undefined {
    return this.options.hubBaseUrlResolver?.currentBaseUrl() ??
      this.options.config.hubBaseUrl;
  }
}
