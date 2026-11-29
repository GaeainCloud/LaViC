import type { AgentRunRecord } from "../agents/agent-run-record.js";
import type { ModelRequestRecord } from "../llm/request-telemetry.js";
import type { SessionJournalEvent } from "./session-journal.js";
import type { TaskGoal } from "./task-goal-types.js";

export interface DecisionRecord extends AgentRunRecord {
  adoption: "pending" | "adopted" | "rejected" | "no_changes" | "not_applicable" | "unknown";
  adoptionReason?: string;
  changes: Array<{ taskGoalId: string; before?: TaskGoal; after?: TaskGoal }>;
}
export interface ActivityEvent {
  sequence: number; timestamp: number; type: string; agentId?: string; agentRunId?: string;
  taskGoalId?: string; commandId?: string; reason?: string; referenceRunId?: string;
}
export interface UsageTotals {
  calls: number; terminal: number; failed: number; cancelled: number;
  input: number; output: number; cachedInput: number; uncachedInput: number; reasoning: number; total: number;
  reported: number; inputReported: number; outputReported: number; cacheReported: number; reasoningReported: number;
  cacheEligibleInput: number; cacheEligibleCachedInput: number; reuse: number; deduped: number; coalesced: number;
}
const emptyTotals = (): UsageTotals => ({ calls: 0, terminal: 0, failed: 0, cancelled: 0, input: 0, output: 0,
  cachedInput: 0, uncachedInput: 0, reasoning: 0, total: 0, reported: 0, inputReported: 0, outputReported: 0,
  cacheReported: 0, reasoningReported: 0, cacheEligibleInput: 0, cacheEligibleCachedInput: 0, reuse: 0, deduped: 0, coalesced: 0 });
function addRequest(t: UsageTotals, r: ModelRequestRecord) {
  t.calls++;
  if (r.status !== "running") t.terminal++;
  if (r.status === "failed") t.failed++;
  if (["cancelled", "interrupted"].includes(r.status)) t.cancelled++;
  const u = r.tokens;
  for (const k of ["input", "output", "cachedInput", "uncachedInput", "reasoning", "total"] as const) t[k] += u[k] ?? 0;
  if (u.total !== null) t.reported++;
  if (u.input !== null) t.inputReported++;
  if (u.output !== null) t.outputReported++;
  if (u.reasoning !== null) t.reasoningReported++;
  if (u.input !== null && u.cachedInput !== null) { t.cacheReported++; t.cacheEligibleInput += u.input; t.cacheEligibleCachedInput += u.cachedInput; }
}
const deltaRequest = (r: ModelRequestRecord) => { const totals = emptyTotals(); addRequest(totals, r); return totals; };
export interface ObservabilityState {
  since: number; sequence: number; runs: DecisionRecord[]; requests: ModelRequestRecord[]; events: ActivityEvent[];
  totals: Record<string, UsageTotals>; seenRequestIds: string[];
}
/** Retained details have an explicit cursor/gap boundary; lifetime aggregates survive eviction and recovery. */
export class DecisionObservability {
  #since = Date.now(); #sequence = 0;
  #runs = new Map<string, DecisionRecord>();
  #requests = new Map<string, ModelRequestRecord>();
  #events: ActivityEvent[] = [];
  #totals: Record<string, UsageTotals> = Object.create(null);
  #seen = new Set<string>();
  constructor(private limits = { runs: 500, requests: 2000, events: 2000 }) {}
  exportState(): ObservabilityState { return structuredClone({ since: this.#since, sequence: this.#sequence, runs: [...this.#runs.values()],
    requests: [...this.#requests.values()], events: this.#events, totals: this.#totals, seenRequestIds: [...this.#seen] }); }
  restore(state: ObservabilityState) {
    const s = structuredClone(state); this.#since = s.since; this.#sequence = s.sequence;
    this.#runs = new Map(s.runs.map(r => [r.agentRunId, r])); this.#requests = new Map(s.requests.map(r => [r.requestId, r]));
    this.#events = s.events; this.#totals = Object.assign(Object.create(null), s.totals); this.#seen = new Set(s.seenRequestIds);
    for (const r of this.#runs.values()) if (r.status === "running") {
      r.status = "cancelled"; r.adoption = "unknown"; r.completedAt = new Date().toISOString(); r.error = "运行中断，无法还原未完成的模型响应";
    }
    for (const r of this.#runs.values()) if (r.status === "completed" && r.adoption === "pending") {
      r.adoption = "unknown"; r.adoptionReason = "进程恢复前未记录任务变更的采纳结果";
    }
    for (const r of [...this.#requests.values()]) if (r.status === "running") this.request({ ...r, status: "interrupted", completedAt: Date.now(), error: "进程恢复后原请求结果未知" });
  }
  stopRuns() {
    for (const r of this.#runs.values()) if (r.status === "running") {
      r.status = "cancelled"; r.adoption = "not_applicable"; r.completedAt = new Date().toISOString(); r.error = "本方规划已停止";
      this.event({ type: "agent.run.cancelled", agentId: r.agentId, agentRunId: r.agentRunId, reason: r.error });
    }
  }
  #trim<T extends { status: string }>(map: Map<string, T>, max: number) {
    for (const [key, value] of map) { if (map.size <= max) break; if (value.status !== "running") map.delete(key); }
  }
  #totalsFor(id: string) { return this.#totals[id] ??= emptyTotals(); }
  event(event: Omit<ActivityEvent, "sequence" | "timestamp">, timestamp = Date.now()) {
    this.#events.push({ ...event, timestamp, sequence: ++this.#sequence });
    if (this.#events.length > this.limits.events) this.#events.splice(0, this.#events.length - this.limits.events);
  }
  journal(event: SessionJournalEvent) {
    if (event.type === "agent.run.started" || event.type === "agent.run.completed") {
      const r = structuredClone(event.record); const old = this.#runs.get(r.agentRunId);
      this.#runs.set(r.agentRunId, { ...r, adoption: r.status === "running" ? "pending" : r.status !== "completed" ? "not_applicable" : r.output.patches.length ? "pending" : "no_changes", changes: old?.changes ?? [] });
      this.#trim(this.#runs, this.limits.runs);
      this.event({ type: event.type, agentId: r.agentId, agentRunId: r.agentRunId, reason: r.error ?? r.trigger.type });
    } else if (["agent.run.noop_cache_hit", "agent.run.semantic_deduped", "agent.run.coalesced"].includes(event.type)) {
      const e = event as unknown as { agentId: string; referenceRunKey?: string; referenceAgentRunId?: string; activeRunKey?: string; reason?: string; skippedRunKey?: string };
      const key = event.type === "agent.run.noop_cache_hit" ? "reuse" : event.type === "agent.run.semantic_deduped" ? "deduped" : "coalesced";
      this.#totalsFor(e.agentId)[key]++;
      this.event({ type: event.type, agentId: e.agentId, reason: e.reason ?? "输入及版本满足复用条件", referenceRunId: e.referenceAgentRunId });
    } else if (event.type === "task_goal.state.changed") {
      this.event({ type: event.type, agentId: event.after.ownerAgentId, agentRunId: event.after.sourceAgentRunId,
        taskGoalId: event.after.taskGoalId, reason: event.reason });
    }
  }
  adoption(runId: string, state: "adopted" | "rejected", reason: string, changes: DecisionRecord["changes"] = []) {
    const r = this.#runs.get(runId); if (!r) return;
    r.adoption = state; r.adoptionReason = reason; r.changes = structuredClone(changes);
    this.event({ type: `decision.${state}`, agentId: r.agentId, agentRunId: runId, reason });
  }
  request(raw: ModelRequestRecord) {
    const r = structuredClone(raw); const old = this.#requests.get(r.requestId);
    if ((!old && this.#seen.has(r.requestId)) || (old && old.status !== "running")) return;
    if (old && (old.agentRunId !== r.agentRunId || old.agentId !== r.agentId)) throw Error("USAGE_SCOPE_CONFLICT");
    const totals = this.#totalsFor(r.agentId);
    if (old) { const previous = deltaRequest(old); for (const k of Object.keys(previous) as Array<keyof UsageTotals>) totals[k] -= previous[k]; }
    const current = deltaRequest(r); for (const k of Object.keys(current) as Array<keyof UsageTotals>) totals[k] += current[k];
    this.#seen.add(r.requestId); this.#requests.set(r.requestId, r); this.#trim(this.#requests, this.limits.requests);
    this.event({ type: `llm.request.${r.status}`, agentId: r.agentId, agentRunId: r.agentRunId, reason: r.error });
  }
  view(filter: { agentId?: string; agentRunId?: string; since?: number } = {}) {
    const selected = (r: { agentId?: string; agentRunId?: string; startedAt?: number; timestamp?: number }) =>
      (!filter.agentId || r.agentId === filter.agentId) && (!filter.agentRunId || r.agentRunId === filter.agentRunId) &&
      (!filter.since || (r.startedAt ?? r.timestamp ?? 0) >= filter.since);
    const requests = [...this.#requests.values()].filter(selected);
    const events = this.#events.filter(selected);
    const totals = emptyTotals(); const byAgent: Record<string, UsageTotals> = Object.create(null);
    const lifetime = !filter.since && !filter.agentRunId;
    if (lifetime) {
      for (const [id, t] of Object.entries(this.#totals)) if (!filter.agentId || filter.agentId === id) byAgent[id] = { ...t };
    } else {
      for (const r of requests) addRequest(byAgent[r.agentId] ??= emptyTotals(), r);
      for (const e of events) if (e.agentId) {
        const t = byAgent[e.agentId] ??= emptyTotals();
        if (e.type === "agent.run.noop_cache_hit") t.reuse++;
        if (e.type === "agent.run.semantic_deduped") t.deduped++;
        if (e.type === "agent.run.coalesced") t.coalesced++;
      }
    }
    for (const t of Object.values(byAgent)) for (const k of Object.keys(t) as Array<keyof UsageTotals>) totals[k] += t[k];
    const runs = [...this.#runs.values()].filter(r => selected({ ...r, startedAt: Date.parse(r.startedAt) })).reverse();
    return structuredClone({ since: this.#since, latestSequence: this.#sequence, oldestSequence: this.#events[0]?.sequence ?? this.#sequence,
      runs, requests, totals, byAgent, cacheEvents: events.filter(e => ["agent.run.noop_cache_hit", "agent.run.semantic_deduped", "agent.run.coalesced"].includes(e.type)).reverse(),
      detailRetention: this.limits, aggregation: lifetime ? "lifetime" : "retained_details", requestsEvicted: this.#seen.size > this.#requests.size,
      cacheHitRatio: totals.cacheEligibleInput > 0 ? totals.cacheEligibleCachedInput / totals.cacheEligibleInput : null });
  }
  history(before?: number, limit = 50) {
    const events = this.#events.filter(e => before === undefined || e.sequence < before).slice(-limit).reverse();
    const oldest = this.#events[0]?.sequence ?? this.#sequence;
    return structuredClone({ events, nextBefore: events.at(-1)?.sequence ?? null,
      hasMore: events.length > 0 && events.at(-1)!.sequence > oldest, oldestSequence: oldest,
      truncated: oldest > 1, latestSequence: this.#sequence });
  }
}
