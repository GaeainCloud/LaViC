import { createHash } from "node:crypto";

import type {
  AgentContract,
  AgentEventSubscription,
} from "../agents/agent-contract.js";

export interface NormalizedWorldEvent {
  raw: Record<string, unknown>;
  eventId: string;
  eventType: string;
  tickId?: number;
  simTime?: number;
  sourceIds: string[];
  entityIds: string[];
  sourceEntityTypes: string[];
  targetEntityTypes: string[];
  entityTypes: string[];
  location?: Record<string, unknown>;
}

export interface EventPlanningTrigger {
  triggerId: string;
  agentId: string;
  subscriptionId: string;
  globalGoalId: string;
  eventTypes: string[];
  eventIds: string[];
  entityIds: string[];
  semanticKeys: string[];
  dedupeKey: string;
  priority: number;
  events: NormalizedWorldEvent[];
}

export interface EventRouterConfig {
  enabled: boolean;
  defaultDebounceTicks: number;
  defaultMaxBatchSize: number;
  maxTriggersPerTick: number;
  maxRunsPerAgentPerTick: number;
  seenEventRetentionTicks: number;
}

export interface EventRouterPlanInput {
  tickId: number;
  contracts: AgentContract[];
  recentEvents?: Array<Record<string, unknown>>;
  worldStateSummary?: Record<string, unknown>;
  activeGlobalGoalIds: string[];
}

export type EventRouterJournalEvent =
  | {
      type: "agent.event.batch.received";
      tickId: number;
      eventCount: number;
      eventIds: string[];
      eventTypes: string[];
    }
  | {
      type: "agent.event.subscription.matched";
      tickId: number;
      agentId: string;
      subscriptionId: string;
      triggerId: string;
      globalGoalId: string;
      eventIds: string[];
      eventTypes: string[];
      entityIds: string[];
      semanticKeys: string[];
      dedupeKey: string;
    }
  | {
      type: "agent.event.subscription.skipped";
      tickId: number;
      agentId?: string;
      subscriptionId?: string;
      eventId?: string;
      eventType?: string;
      dedupeKey?: string;
      reason: string;
    };

export interface EventRouterPlanResult {
  triggers: EventPlanningTrigger[];
  journalEvents: EventRouterJournalEvent[];
}

export const DEFAULT_EVENT_ROUTER_CONFIG: EventRouterConfig = {
  enabled: true,
  defaultDebounceTicks: 1,
  defaultMaxBatchSize: 8,
  maxTriggersPerTick: 12,
  maxRunsPerAgentPerTick: 3,
  seenEventRetentionTicks: 600,
};

export class EventRouter {
  readonly config: EventRouterConfig;

  #seenEventTicks = new Map<string, number>();
  #lastTriggerTickByDedupe = new Map<string, number>();

  constructor(config: Partial<EventRouterConfig> = {}) {
    this.config = {
      ...DEFAULT_EVENT_ROUTER_CONFIG,
      ...config,
      defaultDebounceTicks: nonNegativeInteger(
        config.defaultDebounceTicks,
        DEFAULT_EVENT_ROUTER_CONFIG.defaultDebounceTicks,
      ),
      defaultMaxBatchSize: positiveInteger(
        config.defaultMaxBatchSize,
        DEFAULT_EVENT_ROUTER_CONFIG.defaultMaxBatchSize,
      ),
      maxTriggersPerTick: positiveInteger(
        config.maxTriggersPerTick,
        DEFAULT_EVENT_ROUTER_CONFIG.maxTriggersPerTick,
      ),
      maxRunsPerAgentPerTick: positiveInteger(
        config.maxRunsPerAgentPerTick,
        DEFAULT_EVENT_ROUTER_CONFIG.maxRunsPerAgentPerTick,
      ),
      seenEventRetentionTicks: positiveInteger(
        config.seenEventRetentionTicks,
        DEFAULT_EVENT_ROUTER_CONFIG.seenEventRetentionTicks,
      ),
    };
  }

  route(input: EventRouterPlanInput): EventRouterPlanResult {
    const journalEvents: EventRouterJournalEvent[] = [];
    if (!this.config.enabled) {
      return { triggers: [], journalEvents };
    }

    this.#prune(input.tickId);
    const entityIndex = buildWorldEntityIndex(input.worldStateSummary);
    const freshEvents = normalizeWorldEvents(
      input.recentEvents ?? [],
      entityIndex,
      input.tickId,
    ).filter((event) => {
      if (this.#seenEventTicks.has(event.eventId)) return false;
      this.#seenEventTicks.set(event.eventId, input.tickId);
      return true;
    });

    if (freshEvents.length === 0) {
      return { triggers: [], journalEvents };
    }

    journalEvents.push({
      type: "agent.event.batch.received",
      tickId: input.tickId,
      eventCount: freshEvents.length,
      eventIds: freshEvents.map((event) => event.eventId),
      eventTypes: uniqueStrings(freshEvents.map((event) => event.eventType)),
    });

    const globalGoalId = input.activeGlobalGoalIds[0];
    if (!globalGoalId) {
      journalEvents.push({
        type: "agent.event.subscription.skipped",
        tickId: input.tickId,
        reason: "no_active_global_goal",
      });
      return { triggers: [], journalEvents };
    }

    const candidates: EventPlanningTrigger[] = [];
    const runCountByAgent = new Map<string, number>();

    for (const agent of input.contracts) {
      if (!canProduceTaskGoal(agent)) continue;
      const subscriptions = agent.inputPolicy.eventSubscriptions ?? [];
      for (let index = 0; index < subscriptions.length; index++) {
        const subscription = subscriptions[index];
        const subscriptionId = subscription.id ??
          stableId(["subscription", agent.agentId, index, subscription]);
        const matchedEvents = freshEvents.filter((event) =>
          matchesSubscription(subscription, event),
        );
        if (matchedEvents.length === 0) continue;

        const batches = batchByDedupeKey({
          agent,
          subscription,
          subscriptionId,
          events: matchedEvents,
          tickId: input.tickId,
          config: this.config,
          lastTriggerTickByDedupe: this.#lastTriggerTickByDedupe,
          journalEvents,
        });

        for (const batch of batches) {
          const agentRunCount = runCountByAgent.get(agent.agentId) ?? 0;
          if (agentRunCount >= this.config.maxRunsPerAgentPerTick) {
            journalEvents.push({
              type: "agent.event.subscription.skipped",
              tickId: input.tickId,
              agentId: agent.agentId,
              subscriptionId,
              dedupeKey: batch.dedupeKey,
              reason: "max_runs_per_agent_per_tick",
            });
            continue;
          }
          const triggerId = `event-${sanitizeId(agent.agentId)}-${input.tickId}-${stableId([
            subscriptionId,
            batch.dedupeKey,
            batch.events.map((event) => event.eventId),
          ])}`;
          const trigger: EventPlanningTrigger = {
            triggerId,
            agentId: agent.agentId,
            subscriptionId,
            globalGoalId,
            eventTypes: uniqueStrings(batch.events.map((event) => event.eventType)),
            eventIds: batch.events.map((event) => event.eventId),
            entityIds: uniqueStrings(batch.events.flatMap((event) => event.entityIds)),
            semanticKeys: uniqueStrings(batch.events.map((event) => semanticEventKey(event))),
            dedupeKey: batch.dedupeKey,
            priority: subscription.priority ?? 50,
            events: batch.events,
          };
          candidates.push(trigger);
          runCountByAgent.set(agent.agentId, agentRunCount + 1);
          this.#lastTriggerTickByDedupe.set(batch.ledgerKey, input.tickId);
          journalEvents.push({
            type: "agent.event.subscription.matched",
            tickId: input.tickId,
            agentId: agent.agentId,
            subscriptionId,
            triggerId,
            globalGoalId,
            eventIds: trigger.eventIds,
            eventTypes: trigger.eventTypes,
            entityIds: trigger.entityIds,
            semanticKeys: trigger.semanticKeys,
            dedupeKey: trigger.dedupeKey,
          });
        }
      }
    }

    const triggers = candidates
      .sort((left, right) => right.priority - left.priority)
      .slice(0, this.config.maxTriggersPerTick);
    if (candidates.length > triggers.length) {
      for (const trigger of candidates.slice(triggers.length)) {
        journalEvents.push({
          type: "agent.event.subscription.skipped",
          tickId: input.tickId,
          agentId: trigger.agentId,
          subscriptionId: trigger.subscriptionId,
          dedupeKey: trigger.dedupeKey,
          reason: "max_triggers_per_tick",
        });
      }
    }
    return { triggers, journalEvents };
  }

  state(): {
    enabled: boolean;
    seenEventCount: number;
    dedupeKeyCount: number;
  } {
    return {
      enabled: this.config.enabled,
      seenEventCount: this.#seenEventTicks.size,
      dedupeKeyCount: this.#lastTriggerTickByDedupe.size,
    };
  }

  #prune(tickId: number): void {
    const minTick = tickId - this.config.seenEventRetentionTicks;
    for (const [eventId, seenTick] of this.#seenEventTicks) {
      if (seenTick < minTick) this.#seenEventTicks.delete(eventId);
    }
    for (const [key, seenTick] of this.#lastTriggerTickByDedupe) {
      if (seenTick < minTick) this.#lastTriggerTickByDedupe.delete(key);
    }
  }
}

function normalizeWorldEvents(
  rawEvents: Array<Record<string, unknown>>,
  entityIndex: Map<string, EntityDescriptor>,
  tickId: number,
): NormalizedWorldEvent[] {
  return rawEvents.map((raw, index) => {
    const payload = objectRecord(raw.payload);
    const executorParams = objectRecord(raw.executorParams ?? payload.executorParams);
    const target = objectRecord(raw.target ?? payload.target);
    const source = objectRecord(raw.source ?? payload.source);
    const eventType = stringValue(
      raw.type ??
        raw.eventType ??
        raw.event_type ??
        payload.type ??
        payload.eventType ??
        payload.event_type ??
        payload.eventTypeName,
    ) ?? "world_event";
    const sourceIds = uniqueStrings([
      raw.sourceAgentId,
      raw.source_agent_id,
      raw.detectedBy,
      raw.detected_by,
      raw.sensorId,
      raw.sensor_id,
      payload.sourceAgentId,
      payload.source_agent_id,
      payload.detectedBy,
      payload.detected_by,
      payload.sensorId,
      payload.sensor_id,
      source.agentId,
      source.actorId,
      source.id,
      executorParams.agentId,
      executorParams.agent_id,
      executorParams.observedBy,
      executorParams.observed_by,
      executorParams.aircraftId,
      executorParams.aircraft_id,
      executorParams.payloadId,
      executorParams.payload_id,
    ].map(stringValue));
    const entityIds = uniqueStrings([
      raw.targetId,
      raw.target_id,
      raw.entityId,
      raw.entity_id,
      raw.taskGoalId,
      raw.task_goal_id,
      raw.fireSourceId,
      raw.fire_source_id,
      raw.canonicalTargetId,
      raw.semanticId,
      payload.targetId,
      payload.target_id,
      payload.entityId,
      payload.entity_id,
      payload.taskGoalId,
      payload.task_goal_id,
      payload.fireSourceId,
      payload.fire_source_id,
      payload.canonicalTargetId,
      payload.semanticId,
      executorParams.targetId,
      executorParams.target_id,
      executorParams.fireSourceId,
      executorParams.fire_source_id,
      executorParams.TargetFireSourceId,
      executorParams.aircraftId,
      executorParams.aircraft_id,
      executorParams.payloadId,
      executorParams.payload_id,
      target.id,
      target.targetId,
      target.entityId,
      target.fireSourceId,
      target.canonicalTargetId,
      target.semanticId,
    ].map(stringValue));
    const eventId = stringValue(
      raw.eventId ??
        raw.id ??
        payload.eventId ??
        payload.id,
    ) ?? `event_${tickId}_${index}_${stableId([
      eventType,
      sourceIds,
      entityIds,
      raw.simTime ?? payload.simTime,
    ])}`;
    const targetDescriptors = entityIds
      .map((id) => entityIndex.get(normalizeId(id)))
      .filter((entry): entry is EntityDescriptor => Boolean(entry));
    const sourceDescriptors = sourceIds
      .map((id) => entityIndex.get(normalizeId(id)))
      .filter((entry): entry is EntityDescriptor => Boolean(entry));
    const explicitTargetTypes = [
      raw.targetType,
      raw.entityType,
      payload.targetType,
      payload.entityType,
      target.targetType,
      target.entityType,
      target.type,
    ].map(stringValue);
    const explicitSourceTypes = [
      raw.sourceEntityType,
      raw.sourceType,
      payload.sourceEntityType,
      payload.sourceType,
      source.entityType,
      source.type,
      source.role,
    ].map(stringValue);
    const targetEntityTypes = uniqueStrings([
      ...explicitTargetTypes,
      ...targetDescriptors.flatMap((entry) => entry.types),
    ]);
    const sourceEntityTypes = uniqueStrings([
      ...explicitSourceTypes,
      ...sourceDescriptors.flatMap((entry) => entry.types),
    ]);
    return {
      raw,
      eventId,
      eventType,
      tickId: numberValue(raw.tickId ?? payload.tickId) ?? tickId,
      simTime: numberValue(raw.simTime ?? payload.simTime),
      sourceIds,
      entityIds,
      sourceEntityTypes,
      targetEntityTypes,
      entityTypes: uniqueStrings([...targetEntityTypes, ...sourceEntityTypes]),
      location: objectRecord(
        raw.location ??
          raw.position ??
          payload.location ??
          payload.detectionLocation ??
          payload.position ??
          executorParams.targetLocation ??
          executorParams.dropLocation ??
          executorParams.Location ??
          target.location,
      ),
    };
  });
}

function matchesSubscription(
  subscription: AgentEventSubscription,
  event: NormalizedWorldEvent,
): boolean {
  if (!matchesAnyPattern(event.eventType, subscription.eventTypes)) {
    return false;
  }
  if (
    subscription.entityTypes.length > 0 &&
    !tokensMatchAny(event.entityTypes, subscription.entityTypes)
  ) {
    return false;
  }
  if (
    subscription.sourceEntityTypes.length > 0 &&
    !tokensMatchAny(event.sourceEntityTypes, subscription.sourceEntityTypes)
  ) {
    return false;
  }
  if (
    subscription.targetEntityTypes.length > 0 &&
    !tokensMatchAny(event.targetEntityTypes, subscription.targetEntityTypes)
  ) {
    return false;
  }
  return true;
}

function batchByDedupeKey(input: {
  agent: AgentContract;
  subscription: AgentEventSubscription;
  subscriptionId: string;
  events: NormalizedWorldEvent[];
  tickId: number;
  config: EventRouterConfig;
  lastTriggerTickByDedupe: Map<string, number>;
  journalEvents: EventRouterJournalEvent[];
}): Array<{ dedupeKey: string; ledgerKey: string; events: NormalizedWorldEvent[] }> {
  const batches = new Map<string, {
    dedupeKey: string;
    ledgerKey: string;
    events: NormalizedWorldEvent[];
  }>();
  const maxBatchSize = positiveInteger(
    input.subscription.maxBatchSize,
    input.config.defaultMaxBatchSize,
  );
  const debounceTicks = positiveInteger(
    input.subscription.debounceTicks,
    input.config.defaultDebounceTicks,
  );
  const effectiveDebounceTicks = nonNegativeInteger(
    input.subscription.debounceTicks,
    debounceTicks,
  );

  for (const event of input.events) {
    const dedupeKey = dedupeKeyForEvent(input.subscription, event);
    const ledgerKey = `${input.agent.agentId}:${input.subscriptionId}:${dedupeKey}`;
    const lastTick = input.lastTriggerTickByDedupe.get(ledgerKey);
    if (lastTick !== undefined && input.tickId - lastTick < effectiveDebounceTicks) {
      input.journalEvents.push({
        type: "agent.event.subscription.skipped",
        tickId: input.tickId,
        agentId: input.agent.agentId,
        subscriptionId: input.subscriptionId,
        eventId: event.eventId,
        eventType: event.eventType,
        dedupeKey,
        reason: "debounced",
      });
      continue;
    }
    const batch = batches.get(dedupeKey) ?? { dedupeKey, ledgerKey, events: [] };
    if (batch.events.length < maxBatchSize) {
      batch.events.push(event);
      batches.set(dedupeKey, batch);
    } else {
      input.journalEvents.push({
        type: "agent.event.subscription.skipped",
        tickId: input.tickId,
        agentId: input.agent.agentId,
        subscriptionId: input.subscriptionId,
        eventId: event.eventId,
        eventType: event.eventType,
        dedupeKey,
        reason: "max_batch_size",
      });
    }
  }

  return Array.from(batches.values());
}

function dedupeKeyForEvent(
  subscription: AgentEventSubscription,
  event: NormalizedWorldEvent,
): string {
  const expression = subscription.dedupeKey;
  if (expression) {
    const values = expression
      .split("+")
      .map((entry) => entry.trim())
      .filter((entry) => entry.length > 0)
      .map((field) => stringValue(resolveDedupeField(field, event)))
      .filter((entry): entry is string => Boolean(entry));
    if (values.length > 0) return values.join(":");
  }
  return semanticEventKey(event);
}

function resolveDedupeField(field: string, event: NormalizedWorldEvent): unknown {
  const normalized = normalizeToken(field);
  if (normalized === "eventid") return event.eventId;
  if (normalized === "eventtype") return event.eventType;
  if (normalized === "sourceagentid" || normalized === "sourceid") {
    return pathValues(event.raw, [
      "sourceAgentId",
      "source_agent_id",
      "payload.sourceAgentId",
      "payload.source_agent_id",
    ])[0] ?? event.sourceIds[0];
  }
  if (normalized === "targetid") {
    return pathValues(event.raw, [
      "targetId",
      "target_id",
      "payload.targetId",
      "payload.target_id",
      "executorParams.targetId",
      "executorParams.target_id",
    ])[0] ??
      event.entityIds[0];
  }
  if (normalized === "entityid") {
    return pathValues(event.raw, ["entityId", "entity_id", "payload.entityId", "payload.entity_id"])[0] ??
      event.entityIds[0];
  }
  if (normalized === "taskgoalid") {
    return pathValues(event.raw, ["taskGoalId", "task_goal_id", "payload.taskGoalId", "payload.task_goal_id"])[0];
  }
  if (normalized === "firesourceid") {
    return pathValues(event.raw, [
      "fireSourceId",
      "fire_source_id",
      "payload.fireSourceId",
      "payload.fire_source_id",
      "executorParams.fireSourceId",
      "executorParams.fire_source_id",
      "executorParams.TargetFireSourceId",
    ])[0] ??
      event.entityIds[0];
  }
  if (normalized === "canonicaltargetid") {
    return pathValues(event.raw, ["canonicalTargetId", "payload.canonicalTargetId"])[0] ??
      event.entityIds[0];
  }
  if (normalized === "semanticid") {
    return pathValues(event.raw, ["semanticId", "payload.semanticId"])[0] ??
      event.entityIds[0];
  }
  return getPath(event.raw, field) ?? getPath(objectRecord(event.raw.payload), field);
}

function semanticEventKey(event: NormalizedWorldEvent): string {
  return [
    event.eventType,
    event.entityIds[0],
    event.sourceIds[0],
  ].filter((entry): entry is string => Boolean(entry)).join(":") || event.eventId;
}

function canProduceTaskGoal(agent: AgentContract): boolean {
  return agent.outputPolicy.some((operation) => operation.startsWith("task_goal."));
}

interface EntityDescriptor {
  ids: string[];
  types: string[];
}

function buildWorldEntityIndex(
  worldStateSummary?: Record<string, unknown>,
): Map<string, EntityDescriptor> {
  const index = new Map<string, EntityDescriptor>();
  if (!worldStateSummary) return index;
  for (const collectionName of [
    "platforms",
    "targets",
    "tracks",
    "resourceState",
    "formations",
  ]) {
    const collection = worldStateSummary[collectionName];
    if (!Array.isArray(collection)) continue;
    for (const entry of collection) {
      const record = objectRecord(entry);
      const ids = uniqueStrings([
        record.id,
        record.agentId,
        record.actorId,
        record.instanceId,
        record.platformId,
        record.targetId,
        record.entityId,
        record.fireSourceId,
        record.canonicalTargetId,
        record.semanticId,
        record.payloadId,
      ].map(stringValue));
      if (ids.length === 0) continue;
      const types = uniqueStrings([
        collectionName,
        record.type,
        record.targetType,
        record.entityType,
        record.role,
        record.kind,
        record.category,
        record.label,
        record.displayName,
        record.agentKeyword,
        record.payloadType,
        record.targetName,
      ].map(stringValue));
      const descriptor = { ids, types };
      for (const id of ids) {
        const normalizedId = normalizeId(id);
        const existing = index.get(normalizedId);
        index.set(normalizedId, existing
          ? {
              ids: uniqueStrings([...existing.ids, ...descriptor.ids]),
              types: uniqueStrings([...existing.types, ...descriptor.types]),
            }
          : descriptor);
      }
    }
  }
  return index;
}

function matchesAnyPattern(value: string, patterns: string[]): boolean {
  if (patterns.length === 0) return true;
  const normalizedValue = normalizeToken(value);
  return patterns.some((pattern) => {
    const normalizedPattern = normalizeToken(pattern);
    if (normalizedPattern === "*" || normalizedPattern === "all") return true;
    if (normalizedPattern.endsWith("*")) {
      return normalizedValue.startsWith(normalizedPattern.slice(0, -1));
    }
    return normalizedValue === normalizedPattern;
  });
}

function tokensMatchAny(values: string[], patterns: string[]): boolean {
  if (patterns.length === 0) return true;
  const normalizedValues = values.map(normalizeToken).filter(Boolean);
  return patterns.some((pattern) => {
    const normalizedPattern = normalizeToken(pattern);
    if (normalizedPattern === "*" || normalizedPattern === "all") return true;
    return normalizedValues.some((value) =>
      value === normalizedPattern ||
      value.includes(normalizedPattern) ||
      normalizedPattern.includes(value),
    );
  });
}

function objectRecord(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function positiveInteger(value: unknown, fallback: number): number {
  const parsed = Number(value);
  return Number.isFinite(parsed) && parsed > 0
    ? Math.max(1, Math.round(parsed))
    : fallback;
}

function nonNegativeInteger(value: unknown, fallback: number): number {
  const parsed = Number(value);
  return Number.isFinite(parsed) && parsed >= 0
    ? Math.max(0, Math.round(parsed))
    : fallback;
}

function uniqueStrings(values: Array<string | undefined>): string[] {
  const seen = new Set<string>();
  const result: string[] = [];
  for (const value of values) {
    if (!value) continue;
    const trimmed = value.trim();
    if (!trimmed || seen.has(trimmed)) continue;
    seen.add(trimmed);
    result.push(trimmed);
  }
  return result;
}

function getPath(record: Record<string, unknown>, path: string): unknown {
  const parts = path.split(".").filter((entry) => entry.length > 0);
  let current: unknown = record;
  for (const part of parts) {
    if (!current || typeof current !== "object" || Array.isArray(current)) {
      return undefined;
    }
    current = (current as Record<string, unknown>)[part];
  }
  return current;
}

function pathValues(record: Record<string, unknown>, paths: string[]): unknown[] {
  return paths
    .map((path) => getPath(record, path))
    .filter((value) => value !== undefined);
}

function stableId(parts: unknown[]): string {
  return createHash("sha1").update(JSON.stringify(parts)).digest("hex").slice(0, 12);
}

function sanitizeId(value: string): string {
  const sanitized = value.replace(/[^a-zA-Z0-9_-]+/g, "_");
  return sanitized.length > 0 ? sanitized : "unknown";
}

function normalizeId(value: string): string {
  return value.trim().toLowerCase();
}

function normalizeToken(value: string): string {
  return value.trim().toLowerCase().replace(/[^a-z0-9*]+/g, "");
}
