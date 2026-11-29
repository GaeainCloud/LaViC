import type { LoadedScenario, RuntimeSnapshot } from "../schemas/runtime.js";
import { domainProfile as scenarioDomainProfile } from "./domain-config.js";

export type OodaPhase = "observe" | "orient" | "decide" | "act" | "feedback";
export type EventSeverity = "info" | "warning" | "critical";
export type DisplayQuality = "exact" | "derived" | "fallback";

export type WorldEventMetric = {
  label: string;
  value: string;
  previousValue?: string;
  trend?: "up" | "down" | "flat";
};

export type WorldEventDisplayModel = {
  eventId: string;
  rawEventType: string;
  eventTypeLabel: string;
  categoryLabel: string;
  title: string;
  summary: string;
  oodaPhase?: OodaPhase;
  oodaPhaseLabel?: string;
  sourceId?: string;
  sourceLabel?: string;
  targetId?: string;
  targetLabel?: string;
  executorId?: string;
  executorLabel?: string;
  severity: EventSeverity;
  severityLabel: string;
  confidenceLabel?: string;
  timeLabel: string;
  tick?: number;
  locationLabel?: string;
  metrics: WorldEventMetric[];
  cycleId?: string;
  traceId?: string;
  parentEventId?: string;
  commandId?: string;
  relatedEntityIds: string[];
  isAggregated: boolean;
  aggregateCount?: number;
  children?: WorldEventDisplayModel[];
  quality: DisplayQuality;
  missingFields: string[];
  raw: unknown;
};

export type WorldEventDisplayGroup = {
  groupId: string;
  label: string;
  count: number;
  events: WorldEventDisplayModel[];
};

export type WorldEventDisplayState = {
  rawCount: number;
  displayCount: number;
  keyEventCount: number;
  aggregatedCount: number;
  events: WorldEventDisplayModel[];
  keyEvents: WorldEventDisplayModel[];
  groups: WorldEventDisplayGroup[];
  counts: Record<EventSeverity, number>;
};

type CatalogEntry = {
  label: string;
  severity: EventSeverity;
  categoryLabel: string;
  oodaPhase?: OodaPhase;
  aggregatable?: boolean;
};

type EntityRecord = {
  id: string;
  label: string;
  kind: string;
};

const EVENT_CATALOG: Record<string, CatalogEntry> = {
  target_detected: {
    label: "目标进入感知域",
    severity: "warning",
    categoryLabel: "关键告警",
    oodaPhase: "observe",
  },
  target_updated: {
    label: "目标回波更新",
    severity: "info",
    categoryLabel: "目标/回波更新",
    oodaPhase: "observe",
    aggregatable: true,
  },
  target_removed: {
    label: "目标离开感知域",
    severity: "info",
    categoryLabel: "目标/回波更新",
    oodaPhase: "observe",
  },
  fire_source_detected: {
    label: "发现火源",
    severity: "critical",
    categoryLabel: "火情发现",
    oodaPhase: "observe",
    aggregatable: true,
  },
  fire_detected: {
    label: "发现火源",
    severity: "critical",
    categoryLabel: "火情发现",
    oodaPhase: "observe",
    aggregatable: true,
  },
  fire_intensity_changed: {
    label: "火势强度变化",
    severity: "warning",
    categoryLabel: "火情变化",
    oodaPhase: "observe",
  },
  fire_hp_changed: {
    label: "火源生命值变化",
    severity: "warning",
    categoryLabel: "执行反馈",
    oodaPhase: "feedback",
  },
  decision_dispatched: {
    label: "命令已下发",
    severity: "info",
    categoryLabel: "命令与反馈",
    oodaPhase: "act",
  },
  slow_decision_started: {
    label: "慢决策启动",
    severity: "info",
    categoryLabel: "命令与反馈",
    oodaPhase: "decide",
  },
  slow_decision_completed: {
    label: "慢决策完成",
    severity: "info",
    categoryLabel: "命令与反馈",
    oodaPhase: "decide",
  },
  slow_decision_error: {
    label: "慢决策异常",
    severity: "critical",
    categoryLabel: "关键告警",
    oodaPhase: "decide",
  },
  battle_damage_assessment: {
    label: "毁伤评估反馈",
    severity: "warning",
    categoryLabel: "执行反馈",
    oodaPhase: "feedback",
  },
  runtime_agent_stopped: {
    label: "运行会话停止",
    severity: "warning",
    categoryLabel: "系统/维护事件",
  },
};

export function enrichSnapshotWorldEvents(
  snapshot: RuntimeSnapshot,
  options: { scenario?: LoadedScenario; domainProfile?: string } = {},
): RuntimeSnapshot & { worldEventState: WorldEventDisplayState } {
  const normalized = normalizeWorldEventDisplays(snapshot, snapshot.recentEvents ?? [], options);
  const recentEvents = (snapshot.recentEvents ?? []).map((event, index) => ({
    ...event,
    display: normalized.rawDisplays[index],
  }));
  return {
    ...snapshot,
    recentEvents,
    worldEventState: normalized.state,
  };
}

export function normalizeWorldEventDisplays(
  snapshot: RuntimeSnapshot,
  rawEvents: Array<Record<string, unknown>>,
  options: { scenario?: LoadedScenario; domainProfile?: string } = {},
): { rawDisplays: WorldEventDisplayModel[]; state: WorldEventDisplayState } {
  const domainProfile = options.domainProfile ?? (
    options.scenario ? scenarioDomainProfile(options.scenario) : undefined
  );
  const context = buildEntityContext(snapshot, domainProfile);
  const rawDisplays = rawEvents.map((event, index) =>
    normalizeWorldEventDisplay(event, snapshot, context, index, { domainProfile }),
  );
  const events = aggregateWorldEvents(rawDisplays);
  const keyEvents = events.filter((event) => event.severity !== "info").slice(0, 5);
  const groups = groupWorldEvents(events);
  const counts = {
    info: rawDisplays.filter((event) => event.severity === "info").length,
    warning: rawDisplays.filter((event) => event.severity === "warning").length,
    critical: rawDisplays.filter((event) => event.severity === "critical").length,
  };
  return {
    rawDisplays,
    state: {
      rawCount: rawDisplays.length,
      displayCount: events.length,
      keyEventCount: keyEvents.length,
      aggregatedCount: events.filter((event) => event.isAggregated).length,
      events,
      keyEvents,
      groups,
      counts,
    },
  };
}

export function normalizeWorldEventDisplay(
  event: Record<string, unknown>,
  snapshot: RuntimeSnapshot,
  entityContext = buildEntityContext(snapshot),
  index = 0,
  options: { domainProfile?: string } = {},
): WorldEventDisplayModel {
  const payload = objectRecord(event.payload);
  const rawEventType = rawEventTypeOf(event, payload);
  const eventId = stringValue(event.eventId ?? payload.eventId ?? event.id) ??
    `world_event_${snapshot.recordSig}_${numberValue(event.tickId) ?? numberValue(event.simTime) ?? "live"}_${index}`;
  const sourceId = stringValue(
    event.sourceAgentId ??
      event.detectedBy ??
      event.sensorId ??
      event.agentId ??
      event.sourceId ??
      payload.sourceAgentId ??
      payload.detectedBy ??
      payload.sensorId ??
      payload.agentId ??
      payload.sourceId,
  );
  const targetId = eventTargetIds(event, payload)[0];
  const target = targetId ? entityContext.get(targetId) : undefined;
  const catalog = displayCatalog(rawEventType, event, payload, target, options.domainProfile);
  const executorId = stringValue(event.executorId ?? payload.executorId ?? payload.handledBy);
  const commandId = stringValue(event.commandId ?? payload.commandId);
  const source = sourceId ? entityContext.get(sourceId) : undefined;
  const sourceLabel = source?.label ?? (sourceId ? `实体 ${shortId(sourceId)}` : undefined);
  const targetLabel = target?.label ?? (targetId ? `实体 ${shortId(targetId)}` : undefined);
  const oodaPhase = oodaPhaseOf(event, payload, catalog);
  const locationLabel = locationLabelOf(event, payload);
  const confidenceLabel = confidenceLabelOf(event, payload);
  const metrics = metricsOf(event, payload, confidenceLabel);
  const tick = numberValue(event.tickId ?? payload.tickId ?? event.simTime ?? payload.simTime);
  const timeLabel = timeLabelOf(event, payload);
  const missingFields = missingFieldsOf({
    sourceId,
    sourceLabel,
    targetId,
    targetLabel,
    locationLabel,
    rawEventType,
  });
  const quality = displayQualityOf(rawEventType, missingFields);
  const title = titleOf(catalog, rawEventType, sourceLabel, targetLabel);
  const summary = summaryOf(catalog, rawEventType, sourceLabel, targetLabel, locationLabel);
  const relatedEntityIds = unique([
    sourceId,
    targetId,
    executorId,
  ].filter((value): value is string => Boolean(value)));

  return {
    eventId,
    rawEventType,
    eventTypeLabel: catalog.label,
    categoryLabel: catalog.categoryLabel,
    title,
    summary,
    oodaPhase,
    oodaPhaseLabel: oodaPhase ? oodaPhaseLabel(oodaPhase) : undefined,
    sourceId,
    sourceLabel,
    targetId,
    targetLabel,
    executorId,
    executorLabel: executorId ? `执行器 ${shortId(executorId)}` : undefined,
    severity: catalog.severity,
    severityLabel: severityLabel(catalog.severity),
    confidenceLabel,
    timeLabel,
    tick,
    locationLabel,
    metrics,
    cycleId: stringValue(event.cycleId ?? payload.cycleId),
    traceId: stringValue(event.traceId ?? payload.traceId),
    parentEventId: stringValue(event.parentEventId ?? payload.parentEventId),
    commandId,
    relatedEntityIds,
    isAggregated: false,
    quality,
    missingFields,
    raw: event,
  };
}

function aggregateWorldEvents(events: WorldEventDisplayModel[]): WorldEventDisplayModel[] {
  const buckets = new Map<string, WorldEventDisplayModel[]>();
  const passthrough: WorldEventDisplayModel[] = [];
  for (const event of events) {
    if (!isAggregatable(event)) {
      passthrough.push(event);
      continue;
    }
    const tickWindow = Math.floor((event.tick ?? 0) / 10);
    const targetBucket = isFireSourceDetectionDisplay(event)
      ? event.targetId ?? "unknown-target"
      : "any-target";
    const key = [
      event.rawEventType,
      event.sourceId ?? "unknown-source",
      targetBucket,
      event.oodaPhase ?? "none",
      tickWindow,
    ].join(":");
    const bucket = buckets.get(key) ?? [];
    bucket.push(event);
    buckets.set(key, bucket);
  }

  const aggregated: WorldEventDisplayModel[] = [];
  for (const bucket of buckets.values()) {
    if (bucket.length < 3) {
      passthrough.push(...bucket);
      continue;
    }
    aggregated.push(aggregateBucket(bucket));
  }
  return [...passthrough, ...aggregated]
    .sort((left, right) => severityRank(right.severity) - severityRank(left.severity) ||
      (right.tick ?? 0) - (left.tick ?? 0));
}

function aggregateBucket(bucket: WorldEventDisplayModel[]): WorldEventDisplayModel {
  const first = bucket[0];
  const targetLabels = unique(bucket.map((event) => event.targetLabel).filter((value): value is string => Boolean(value)));
  const sourceLabel = first.sourceLabel ?? "未知来源";
  const targetText = targetLabels.slice(0, 3).join("、") + (targetLabels.length > 3 ? `等 ${targetLabels.length} 个目标` : "");
  return {
    ...first,
    eventId: `agg:${first.rawEventType}:${first.sourceId ?? "unknown"}:${first.tick ?? "live"}:${bucket.length}`,
    title: `${first.eventTypeLabel} ${bucket.length} 条`,
    summary: `${sourceLabel} 连续更新 ${bucket.length} 条态势事件${targetText ? `，涉及 ${targetText}` : ""}`,
    metrics: [
      { label: "聚合数量", value: `${bucket.length} 条` },
      { label: "涉及目标", value: `${targetLabels.length || bucket.length} 个` },
    ],
    isAggregated: true,
    aggregateCount: bucket.length,
    children: bucket,
    relatedEntityIds: unique(bucket.flatMap((event) => event.relatedEntityIds)),
    raw: bucket.map((event) => event.raw),
  };
}

function groupWorldEvents(events: WorldEventDisplayModel[]): WorldEventDisplayGroup[] {
  const groups = new Map<string, WorldEventDisplayGroup>();
  for (const event of events) {
    const groupId = categoryOf(event);
    const group = groups.get(groupId) ?? {
      groupId,
      label: groupId,
      count: 0,
      events: [],
    };
    group.events.push(event);
    group.count += 1;
    groups.set(groupId, group);
  }
  return Array.from(groups.values()).sort((left, right) => groupRank(left.label) - groupRank(right.label));
}

function categoryOf(event: WorldEventDisplayModel): string {
  return event.categoryLabel ||
    (event.severity === "critical" ? "关键告警" : event.severity === "warning" ? "态势变化" : "系统/维护事件");
}

function isAggregatable(event: WorldEventDisplayModel): boolean {
  return eventCatalogAggregatable(event) &&
    !event.commandId &&
    !event.traceId;
}

function eventCatalogAggregatable(event: WorldEventDisplayModel): boolean {
  if (EVENT_CATALOG[event.rawEventType]?.aggregatable) {
    return true;
  }
  return isFireSourceDetectionDisplay(event);
}

function isFireSourceDetectionDisplay(event: WorldEventDisplayModel): boolean {
  return event.eventTypeLabel === EVENT_CATALOG.fire_source_detected.label &&
    event.categoryLabel === EVENT_CATALOG.fire_source_detected.categoryLabel;
}

function buildEntityContext(snapshot: RuntimeSnapshot, domainProfile?: string): Map<string, EntityRecord> {
  const map = new Map<string, EntityRecord>();
  const add = (raw: Record<string, unknown>, fallbackKind: string) => {
    const ids = entityReferenceIds(raw, domainProfile);
    const id = ids[0];
    if (!id) return;
    const label = entityLabel(raw, id);
    const record = {
      id,
      label,
      kind: stringValue(raw.targetType ?? raw.type ?? raw.agentKey) ?? fallbackKind,
    };
    for (const ref of ids) map.set(ref, record);
  };
  for (const platform of snapshot.platforms ?? []) add(platform, "platform");
  for (const target of snapshot.targets ?? []) add(target, "target");
  for (const track of snapshot.tracks ?? []) add(track, "track");
  return map;
}

function displayCatalog(
  rawEventType: string,
  event: Record<string, unknown>,
  payload: Record<string, unknown>,
  target?: EntityRecord,
  domainProfile?: string,
): CatalogEntry {
  if (
    domainProfile === "forest-fire" &&
    rawEventType === "target_detected" &&
    isFireSourceKind(target?.kind)
  ) {
    return EVENT_CATALOG.fire_source_detected;
  }
  if (!isForestFireEventType(rawEventType)) {
    const catalog = EVENT_CATALOG[rawEventType];
    if (catalog) return catalog;
  }
  if (domainProfile === "forest-fire" && EVENT_CATALOG[rawEventType]) {
    return EVENT_CATALOG[rawEventType];
  }
  return inferCatalog(rawEventType, event, payload, domainProfile);
}

function isForestFireEventType(rawEventType: string): boolean {
  return rawEventType.startsWith("fire_") || rawEventType.includes("fire_source");
}

function isFireSourceKind(value: unknown): boolean {
  const text = String(value ?? "").toLowerCase();
  return text.includes("fire_source") ||
    text.includes("fire-source") ||
    text.includes("fire source") ||
    text.includes("火源");
}

function eventTargetIds(
  event: Record<string, unknown>,
  payload: Record<string, unknown>,
): string[] {
  const target = objectRecord(event.target ?? payload.target);
  return uniqueStrings([
    event.targetId,
    event.target_id,
    event.entityId,
    event.entity_id,
    event.fireSourceId,
    event.fire_source_id,
    event.canonicalTargetId,
    event.semanticId,
    payload.targetId,
    payload.target_id,
    payload.entityId,
    payload.entity_id,
    payload.fireSourceId,
    payload.fire_source_id,
    payload.canonicalTargetId,
    payload.semanticId,
    target.targetId,
    target.target_id,
    target.entityId,
    target.entity_id,
    target.fireSourceId,
    target.fire_source_id,
    target.canonicalTargetId,
    target.semanticId,
    target.id,
    event.targetAliases,
    payload.targetAliases,
    target.targetAliases,
  ]);
}

function entityReferenceIds(raw: Record<string, unknown>, domainProfile?: string): string[] {
  const ids = uniqueStrings([
    raw.targetId,
    raw.target_id,
    raw.id,
    raw.agentId,
    raw.agent_id,
    raw.entityId,
    raw.entity_id,
    raw.fireSourceId,
    raw.fire_source_id,
    raw.canonicalTargetId,
    raw.semanticId,
    raw.agentInstId,
    raw.runtime_agent_id,
    raw.entitySignature,
    raw.agentKeyword,
    raw.agentKey,
    raw.targetAliases,
  ]);
  for (const value of [
    raw.entitySignature,
    raw.agentKeyword,
    raw.agentKey,
    raw.targetName,
    raw.label,
    raw.displayName,
    raw.agentName,
    raw.instanceName,
  ]) {
    const alias = semanticAliasFromText(value, domainProfile);
    if (alias && !ids.includes(alias)) ids.push(alias);
  }
  return ids;
}

function semanticAliasFromText(value: unknown, domainProfile?: string): string | undefined {
  if (domainProfile !== "forest-fire") return undefined;
  const text = stringValue(value);
  if (!text) return undefined;
  const normalized = text.toLowerCase().replaceAll("_", "-");
  const match = normalized.match(/fire\s*-?\s*source\s*-?\s*0*(\d+)/) ??
    normalized.match(/fire-source-0*(\d+)/) ??
    text.match(/火源\s*0*(\d+)/);
  return match ? `fire-source-${match[1].padStart(3, "0")}` : undefined;
}

function uniqueStrings(values: unknown[]): string[] {
  const result: string[] = [];
  const seen = new Set<string>();
  const visit = (value: unknown) => {
    if (Array.isArray(value)) {
      for (const entry of value) visit(entry);
      return;
    }
    const text = stringValue(value);
    if (!text || seen.has(text)) return;
    seen.add(text);
    result.push(text);
  };
  for (const value of values) visit(value);
  return result;
}

function entityLabel(raw: Record<string, unknown>, id: string): string {
  const label = stringValue(
    raw.displayName ??
      raw.instanceName ??
      raw.agentName ??
      raw.targetName ??
      raw.name ??
      raw.label ??
      raw.agentLabel,
  );
  const suffix = shortId(id);
  if (!label) return `实体 ${suffix}`;
  return label;
}

function rawEventTypeOf(event: Record<string, unknown>, payload: Record<string, unknown>): string {
  const type = stringValue(
    event.type ??
      event.eventType ??
      event.event_type ??
      payload.eventType ??
      payload.event_type ??
      payload.baseEventType ??
      payload.eventTypeName,
  ) ?? "world_event";
  return normalizeType(type);
}

function inferCatalog(
  rawEventType: string,
  event: Record<string, unknown>,
  payload: Record<string, unknown>,
  domainProfile?: string,
): CatalogEntry {
  const text = [
    rawEventType,
    event.type,
    payload.eventType,
    payload.eventTypeName,
    payload.baseEventType,
  ].join(" ").toLowerCase();
  if (domainProfile === "forest-fire" && text.includes("fire") && text.includes("detect")) {
    return EVENT_CATALOG.fire_source_detected;
  }
  if (text.includes("fail") || text.includes("error")) {
    return { label: "任务/系统异常", severity: "critical", categoryLabel: "关键告警" };
  }
  if (text.includes("dispatch") || text.includes("command")) {
    return EVENT_CATALOG.decision_dispatched;
  }
  if (text.includes("remove")) {
    return EVENT_CATALOG.target_removed;
  }
  if (text.includes("update")) {
    return EVENT_CATALOG.target_updated;
  }
  if (text.includes("detect") || text.includes("add")) {
    return EVENT_CATALOG.target_detected;
  }
  return {
    label: `事件 ${rawEventType}`,
    severity: "info",
    categoryLabel: "系统/维护事件",
  };
}

function oodaPhaseOf(
  event: Record<string, unknown>,
  payload: Record<string, unknown>,
  catalog: CatalogEntry,
): OodaPhase | undefined {
  const ooda = objectRecord(payload.ooda);
  const value = stringValue(
    ooda.stage ??
      event.oodaStage ??
      payload.oodaStage ??
      payload.ooda_phase ??
      payload.actionTypeOODA ??
      payload.action_type_ooda,
  );
  const normalized = normalizeType(value ?? "");
  if (normalized === "observe" || normalized === "orient" || normalized === "decide" || normalized === "act" || normalized === "feedback") {
    return normalized;
  }
  return catalog.oodaPhase;
}

function titleOf(
  catalog: CatalogEntry,
  rawEventType: string,
  sourceLabel?: string,
  targetLabel?: string,
): string {
  if (rawEventType === "target_detected") return `发现：${targetLabel ?? "未知目标"}`;
  if (rawEventType === "target_updated") return `回波更新：${targetLabel ?? "未知目标"}`;
  if (rawEventType === "target_removed") return `回波清除：${targetLabel ?? "未知目标"}`;
  if (catalog.severity === "critical" && targetLabel) return `${catalog.label}：${targetLabel}`;
  return targetLabel ? `${catalog.label}：${targetLabel}` : sourceLabel ? `${catalog.label}：${sourceLabel}` : catalog.label;
}

function summaryOf(
  catalog: CatalogEntry,
  rawEventType: string,
  sourceLabel?: string,
  targetLabel?: string,
  locationLabel?: string,
): string {
  const source = sourceLabel ?? "未知来源";
  const target = targetLabel ?? "未知对象";
  if (rawEventType === "target_detected") {
    return `${source} 在感知域内发现 ${target}${locationLabel ? `，位置 ${locationLabel}` : ""}`;
  }
  if (rawEventType === "target_updated") {
    return `${source} 更新了 ${target} 的位置和回波信息${locationLabel ? `，位置 ${locationLabel}` : ""}`;
  }
  if (rawEventType === "target_removed") {
    return `${source} 对 ${target} 的回波已清除，目标离开当前感知域`;
  }
  return `${catalog.label}${targetLabel ? `，关联 ${target}` : ""}${locationLabel ? `，位置 ${locationLabel}` : ""}`;
}

function metricsOf(
  event: Record<string, unknown>,
  payload: Record<string, unknown>,
  confidenceLabel?: string,
): WorldEventMetric[] {
  const metrics: WorldEventMetric[] = [];
  if (confidenceLabel) metrics.push({ label: "置信度", value: confidenceLabel });
  const distance = numberValue(event.distance ?? payload.distance);
  if (distance !== undefined) metrics.push({ label: "距离", value: distanceLabel(distance) });
  const speed = numberValue(event.speed ?? payload.speed);
  if (speed !== undefined) metrics.push({ label: "速度", value: `${Math.round(speed)} m/s` });
  const heading = numberValue(event.heading ?? payload.heading);
  if (heading !== undefined) metrics.push({ label: "航向", value: `${Math.round(heading)}°` });
  const intensity = numberValue(event.intensity ?? payload.intensity);
  if (intensity !== undefined) metrics.push({ label: "火势强度", value: percentOrNumber(intensity) });
  const hp = numberValue(event.hp ?? payload.hp ?? event.health ?? payload.health);
  if (hp !== undefined) metrics.push({ label: "生命值", value: percentOrNumber(hp) });
  return metrics;
}

function locationLabelOf(event: Record<string, unknown>, payload: Record<string, unknown>): string | undefined {
  const loc = objectRecord(
    event.location ??
      event.position ??
      event.detectionLocation ??
      payload.location ??
      payload.position ??
      payload.detectionLocation,
  );
  const lon = numberValue(loc.lon ?? loc.lng ?? loc.longitude);
  const lat = numberValue(loc.lat ?? loc.latitude);
  if (lon === undefined || lat === undefined) return undefined;
  const hgt = numberValue(loc.hgt ?? loc.alt ?? loc.height);
  return `${lon.toFixed(4)}, ${lat.toFixed(4)} H=${hgt !== undefined ? Math.round(hgt) : "—"}`;
}

function confidenceLabelOf(event: Record<string, unknown>, payload: Record<string, unknown>): string | undefined {
  const value = numberValue(event.confidence ?? payload.confidence);
  if (value === undefined) return undefined;
  const pct = value > 1 ? value : value * 100;
  return `${Math.round(pct)}%`;
}

function timeLabelOf(event: Record<string, unknown>, payload: Record<string, unknown>): string {
  const simTime = numberValue(event.simTime ?? payload.simTime);
  if (simTime !== undefined) return `T+${Math.round(simTime)}`;
  const tick = numberValue(event.tickId ?? payload.tickId);
  if (tick !== undefined) return `Tick ${Math.round(tick)}`;
  return "LIVE";
}

function missingFieldsOf(input: {
  sourceId?: string;
  sourceLabel?: string;
  targetId?: string;
  targetLabel?: string;
  locationLabel?: string;
  rawEventType: string;
}): string[] {
  const missing: string[] = [];
  if (input.rawEventType === "world_event") missing.push("rawEventType");
  if (!input.sourceId) missing.push("sourceId");
  if (input.sourceId && !input.sourceLabel) missing.push("sourceLabel");
  if (!input.targetId) missing.push("targetId");
  if (input.targetId && !input.targetLabel) missing.push("targetLabel");
  if (!input.locationLabel) missing.push("location");
  return missing;
}

function displayQualityOf(rawEventType: string, missingFields: string[]): DisplayQuality {
  if (!EVENT_CATALOG[rawEventType]) return "fallback";
  return missingFields.length ? "derived" : "exact";
}

function severityLabel(severity: EventSeverity): string {
  if (severity === "critical") return "关键";
  if (severity === "warning") return "关注";
  return "信息";
}

function oodaPhaseLabel(phase: OodaPhase): string {
  if (phase === "observe") return "观察";
  if (phase === "orient") return "判断";
  if (phase === "decide") return "决策";
  if (phase === "act") return "行动";
  return "反馈";
}

function severityRank(severity: EventSeverity): number {
  if (severity === "critical") return 3;
  if (severity === "warning") return 2;
  return 1;
}

function groupRank(label: string): number {
  const rank = ["关键告警", "火情发现", "火情变化", "执行反馈", "命令与反馈", "目标/回波更新", "执行器状态", "系统/维护事件"].indexOf(label);
  return rank >= 0 ? rank : 99;
}

function normalizeType(value: string): string {
  return value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "");
}

function objectRecord(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function stringValue(value: unknown): string | undefined {
  if (typeof value === "string" && value.trim()) return value.trim();
  if (typeof value === "number" && Number.isFinite(value)) return String(value);
  return undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function shortId(id: string): string {
  return id.length > 8 ? id.slice(-6) : id;
}

function unique(values: string[]): string[] {
  return Array.from(new Set(values));
}

function distanceLabel(value: number): string {
  return Math.abs(value) >= 1000 ? `${(value / 1000).toFixed(1)} km` : `${Math.round(value)} m`;
}

function percentOrNumber(value: number): string {
  if (value >= 0 && value <= 1) return `${Math.round(value * 100)}%`;
  return `${Math.round(value)}`;
}
