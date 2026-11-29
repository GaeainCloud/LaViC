import type { RuntimeSnapshot } from "../schemas/runtime.js";
import {
  summarizeCommandAck,
  summarizeContact,
  summarizeEvent,
  summarizePlatform,
} from "../llm/summaries.js";

export interface RuntimeContextPolicy {
  enabled?: boolean;
  maxPlatforms?: number;
  maxTracks?: number;
  maxTargets?: number;
  maxEvents?: number;
  maxCommandAcks?: number;
  includeFailedAcksAlways?: boolean;
  activePlanMode?: "hash-and-goals" | "full";
}

export const DEFAULT_RUNTIME_CONTEXT_POLICY: Required<RuntimeContextPolicy> = {
  enabled: false,
  maxPlatforms: 6,
  maxTracks: 4,
  maxTargets: 4,
  maxEvents: 4,
  maxCommandAcks: 8,
  includeFailedAcksAlways: true,
  activePlanMode: "hash-and-goals",
};

export function normalizeRuntimeContextPolicy(
  policy: RuntimeContextPolicy | undefined,
): Required<RuntimeContextPolicy> {
  return {
    ...DEFAULT_RUNTIME_CONTEXT_POLICY,
    ...(policy ?? {}),
  };
}

export function reduceRuntimeSnapshot(input: {
  snapshot: RuntimeSnapshot;
  focusAgentId?: string;
  policy?: RuntimeContextPolicy;
}) {
  const policy = normalizeRuntimeContextPolicy(input.policy);
  const focusAgentId = input.focusAgentId;
  const tracks = stableRecords(
    input.snapshot.tracks.map((track) => summarizeContact(track)),
  );
  const targets = stableRecords(
    input.snapshot.targets.map((target) => summarizeContact(target)),
  );
  const relevantAgentIds = new Set<string>();
  if (focusAgentId) {
    relevantAgentIds.add(focusAgentId);
  }
  for (const record of [...tracks, ...targets]) {
    for (const key of ["sourceAgentId", "targetId", "agentId"] as const) {
      const value = record[key];
      if (typeof value === "string" && value) {
        relevantAgentIds.add(value);
      }
    }
  }

  const focusedTracks = focusAgentId
    ? tracks.filter((track) => recordReferences(track, relevantAgentIds))
    : [];
  const focusedTargets = focusAgentId
    ? targets.filter((target) => recordReferences(target, relevantAgentIds))
    : [];
  const platforms = stableRecords(
    input.snapshot.platforms.map((platform) => summarizePlatform(platform)),
  );
  const focusedPlatforms =
    relevantAgentIds.size > 0
      ? platforms.filter((platform) => {
          const id = entityId(platform);
          return Boolean(id && relevantAgentIds.has(id));
        })
      : [];

  const events = stableRecords(
    input.snapshot.recentEvents
      .filter((event) => {
        const eventType = String(event.eventType ?? event.type ?? event.kind ?? "");
        return eventType && eventType !== "event_summary" && eventType !== "command_ack";
      })
      .map((event) => summarizeEvent(event)),
  ).slice(-policy.maxEvents);
  const acks = selectCommandAcks(input.snapshot.commandAcks, policy);
  const resourceState = stableRecords(
    input.snapshot.resourceState.map((item) => {
      const summary: Record<string, unknown> = {};
      for (const key of ["agentId", "source", "status", "sensingInfoCount"]) {
        const value = item[key];
        if (
          typeof value === "string" ||
          (typeof value === "number" && Number.isFinite(value))
        ) {
          summary[key] = value;
        }
      }
      return summary;
    }),
  ).slice(0, 4);

  return {
    runtime: {
      recordSig: input.snapshot.recordSig,
      snapshotRef: input.snapshot.snapshotRef,
      simTime: input.snapshot.simTime,
      stepFreq: input.snapshot.stepFreq,
      health: {
        gaeactor: input.snapshot.health.gaeactor,
      },
    },
    counts: {
      platforms: input.snapshot.platforms.length,
      tracks: input.snapshot.tracks.length,
      targets: input.snapshot.targets.length,
      formations: input.snapshot.formations.length,
      resourceState: input.snapshot.resourceState.length,
      recentEvents: input.snapshot.recentEvents.length,
      commandAcks: input.snapshot.commandAcks.length,
    },
    platforms: (focusedPlatforms.length > 0 ? focusedPlatforms : platforms)
      .slice(0, policy.maxPlatforms),
    tracks: (focusedTracks.length > 0 ? focusedTracks : tracks)
      .slice(0, policy.maxTracks),
    targets: (focusedTargets.length > 0 ? focusedTargets : targets)
      .slice(0, policy.maxTargets),
    events,
    commandAcks: acks,
    resourceState,
  };
}

export function selectCommandAcks(
  commandAcks: Array<Record<string, unknown>>,
  policy: Required<RuntimeContextPolicy>,
): Array<Record<string, unknown>> {
  const summarized = stableRecords(commandAcks.map((ack) => summarizeCommandAck(ack)));
  const failed = policy.includeFailedAcksAlways
    ? summarized.filter((ack) => isFailedOrRejectedAck(ack))
    : [];
  const failedIds = new Set(failed.map((ack) => String(ack.commandId ?? "")));
  const recentLimit = Math.max(policy.maxCommandAcks - failed.length, 0);
  const recent = recentLimit > 0
    ? summarized
        .filter((ack) => !failedIds.has(String(ack.commandId ?? "")))
        .slice(-recentLimit)
    : [];
  return stableRecords([...failed, ...recent]);
}

export function isFailedOrRejectedAck(ack: Record<string, unknown>): boolean {
  const status = String(ack.status ?? "").toLowerCase();
  return [
    "failed",
    "failure",
    "error",
    "rejected",
    "denied",
    "timeout",
    "aborted",
  ].some((marker) => status.includes(marker));
}

function stableRecords<T extends Record<string, unknown>>(records: T[]): T[] {
  return [...records].sort((left, right) =>
    stableRecordKey(left).localeCompare(stableRecordKey(right)),
  );
}

function stableRecordKey(record: Record<string, unknown>): string {
  return [
    record.eventId,
    record.commandId,
    record.targetId,
    record.trackId,
    record.agentId,
    record.sourceAgentId,
    record.id,
    record.name,
    record.eventType,
  ]
    .map((value) => String(value ?? ""))
    .join("|");
}

function recordReferences(record: Record<string, unknown>, ids: Set<string>): boolean {
  return ["sourceAgentId", "targetId", "agentId", "id"].some((key) => {
    const value = record[key];
    return typeof value === "string" && ids.has(value);
  });
}

function entityId(record: Record<string, unknown>): string | undefined {
  const value = record.agentId ?? record.id;
  return typeof value === "string" && value ? value : undefined;
}
