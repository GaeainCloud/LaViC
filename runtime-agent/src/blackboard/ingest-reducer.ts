// ---------------------------------------------------------------------------
// MIR-162 §3 — Snapshot/Event/Ack → Blackboard Fact reducer
// ---------------------------------------------------------------------------

import type { RuntimeSnapshot, RuntimeEvent } from "../schemas/runtime.js";
import type {
  BlackboardFact,
  WorldEntityFact,
  TombstoneFact,
  RuntimeSnapshotFact,
  CommandAckFact,
} from "./facts.js";
import type { BlackboardRegionMapping, BlackboardMetadataMapping } from "../runtime/blackboard.js";

export type IdSet = Map<string, Set<string>>; // region → set of active keys

/**
 * Build the set of currently active entity IDs per region.
 * Used to detect vanished entities for tombstone generation.
 */
export function activeIdSet(
  regionMappings: BlackboardRegionMapping[],
  snapshot: RuntimeSnapshot,
): IdSet {
  const idSet = new Map<string, Set<string>>();
  for (const mapping of regionMappings) {
    const field = String(mapping.sourceField);
    const items = (snapshot as Record<string, unknown>)[field];
    if (!Array.isArray(items)) continue;

    const keys = new Set<string>();
    for (const item of items) {
      if (!item || typeof item !== "object") continue;
      const record = item as Record<string, unknown>;
      const id = mapping.keyFields
        .map((kf) => record[kf])
        .find((v) => typeof v === "string") as string | undefined;
      if (id) keys.add(id);
    }
    idSet.set(field, keys);
  }
  return idSet;
}

/**
 * Ingest a snapshot into blackboard facts.
 *
 * For each entity in the snapshot, generates a `world.entity` fact.
 * For entities present in `currentRegions` but absent from the snapshot,
 * generates a `world.tombstone` fact.
 */
export function ingestSnapshot(
  snapshot: RuntimeSnapshot,
  tickId: number,
  regionMappings: BlackboardRegionMapping[],
  metadataMappings: BlackboardMetadataMapping[],
  previousActiveIds?: IdSet,
): Array<Omit<BlackboardFact, "factId" | "revision">> {
  const facts: Array<Omit<BlackboardFact, "factId" | "revision">> = [];
  const newActiveIds = activeIdSet(regionMappings, snapshot);

  // --- World entity facts ---
  for (const mapping of regionMappings) {
    const field = String(mapping.sourceField);
    const items = (snapshot as Record<string, unknown>)[field];
    if (!Array.isArray(items)) continue;

    for (const item of items) {
      if (!item || typeof item !== "object") continue;
      const record = item as Record<string, unknown>;
      const id = mapping.keyFields
        .map((kf) => record[kf])
        .find((v) => typeof v === "string") as string | undefined
        ?? `entry_${Math.random().toString(36).slice(2, 8)}`;

      const entityFact: WorldEntityFact = {
        entityId: id,
        entityType: field,
        region: field,
        displayName:
          (record.instanceName ?? record.agentName ?? record.displayName ?? record.label) as
            | string
            | undefined,
        data: record,
      };

      facts.push({
        factType: "world.entity",
        region: field,
        key: id,
        tickId,
        simTime: snapshot.simTime ?? 0,
        observedTick: tickId,
        lastSeenTick: tickId,
        source: "snapshot",
        provenance: { snapshotRef: snapshot.snapshotRef ?? undefined },
        value: entityFact as unknown,
        tombstone: false,
      });
    }
  }

  // --- Tombstone facts (entities that vanished) ---
  if (previousActiveIds) {
    for (const mapping of regionMappings) {
      const field = String(mapping.sourceField);
      const prevIds = previousActiveIds.get(field);
      if (!prevIds) continue;
      const newIds = newActiveIds.get(field) ?? new Set<string>();

      for (const id of prevIds) {
        if (!newIds.has(id)) {
          const tombstone: TombstoneFact = {
            entityId: id,
            entityType: field,
            region: field,
            vanishedAtTick: tickId,
            previousRevision: 0, // will be assigned by FactStore
          };
          facts.push({
            factType: "world.tombstone",
            region: field,
            key: id,
            tickId,
            simTime: snapshot.simTime ?? 0,
            observedTick: tickId,
            lastSeenTick: tickId,
            source: "snapshot",
            provenance: { snapshotRef: snapshot.snapshotRef ?? undefined },
            value: tombstone as unknown,
            tombstone: true,
          });
        }
      }
    }
  }

  // --- Runtime snapshot metadata ---
  const metaFact: RuntimeSnapshotFact = {
    recordSig: String(snapshot.recordSig ?? ""),
    simTime: snapshot.simTime ?? 0,
    stepFreq: snapshot.stepFreq ?? 0,
    health: snapshot.health ?? {},
  };
  facts.push({
    factType: "runtime.event",
    region: "snapshot",
    key: "runtime",
    tickId,
    simTime: snapshot.simTime ?? 0,
    source: "runtime",
    provenance: { snapshotRef: snapshot.snapshotRef ?? undefined },
    value: metaFact as unknown,
    tombstone: false,
  });

  return facts;
}

/**
 * Ingest a control-plane event into blackboard facts.
 * Phase 1 stub — dispatches event type to appropriate fact type.
 */
export function ingestEvent(
  event: RuntimeEvent,
  tickId: number,
): Array<Omit<BlackboardFact, "factId" | "revision">> {
  const facts: Array<Omit<BlackboardFact, "factId" | "revision">> = [];
  const payload = event.payload ?? {};

  // Command ack from control plane
  if (
    (event.type?.includes("command") || event.type?.includes("dispatch")) &&
    payload.commandId
  ) {
    const ackFact: CommandAckFact = {
      commandId: String(payload.commandId),
      action: String(payload.action ?? ""),
      agentId: payload.agentId != null ? String(payload.agentId) : undefined,
      targetId: payload.targetId != null ? String(payload.targetId) : undefined,
      status: String(payload.status ?? "accepted") as CommandAckFact["status"],
      handledBy: payload.handledBy != null ? String(payload.handledBy) : undefined,
    };
    facts.push({
      factType: "command.ack",
      region: "command",
      key: String(payload.commandId),
      tickId,
      simTime: 0,
      source: "control-plane",
      provenance: {},
      value: ackFact as unknown,
      tombstone: false,
    });
  }

  return facts;
}

/**
 * Populate a region name → keys map from an existing region (e.g., from the store).
 */
export function currentActiveIds(
  regions: Map<string, Map<string, unknown>>,
  regionMappings: BlackboardRegionMapping[],
): IdSet {
  const idSet = new Map<string, Set<string>>();
  for (const mapping of regionMappings) {
    const field = String(mapping.sourceField);
    const region = regions.get(field);
    if (region) {
      idSet.set(field, new Set(region.keys()));
    }
  }
  return idSet;
}
