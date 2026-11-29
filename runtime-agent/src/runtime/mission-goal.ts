import { z } from "zod";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { FactionError, type FactionRunScope } from "./faction-registry.js";

export type Predicate =
  | { op: "all" | "any"; items: Predicate[] }
  | { op: "metric"; metricId: string; args: Record<string, unknown>; compare: "eq" | "gte" | "lte"; value: number | string | boolean; maxEvidenceAgeMs: number }
  | { op: "maintain"; condition: Predicate; duration: { clock: "simulation" | "wall"; seconds: number } };

export const predicateSchema: z.ZodType<Predicate> = z.lazy(() => z.union([
  z.object({ op: z.enum(["all", "any"]), items: z.array(predicateSchema).min(1).max(32) }).strict(),
  z.object({
    op: z.literal("metric"), metricId: z.string().min(1), args: z.record(z.string(), z.unknown()),
    compare: z.enum(["eq", "gte", "lte"]), value: z.union([z.number().finite(), z.string(), z.boolean()]),
    maxEvidenceAgeMs: z.number().int().positive().max(3_600_000),
  }).strict(),
  z.object({ op: z.literal("maintain"), condition: predicateSchema,
    duration: z.object({ clock: z.enum(["simulation", "wall"]), seconds: z.number().positive().max(86400) }).strict(),
  }).strict(),
]));

export const missionInputSchema = z.object({
  missionGoalId: z.string().min(1).max(128),
  objective: z.string().trim().min(1).max(8000),
  expectedOutcomes: z.array(z.string().trim().min(1).max(2000)).max(32).default([]),
  guidanceConstraints: z.array(z.string().trim().min(1).max(2000)).max(32).default([]),
  assessmentDimensions: z.array(z.object({
    id: z.string().trim().min(1).max(128), title: z.string().trim().min(1).max(2000),
    criterion: predicateSchema.optional(),
  }).strict()).max(32).default([]),
  planningMode: z.enum(["review_only", "decompose", "automatic"]).optional(),
  successCriteria: predicateSchema.optional(),
  failureCriteria: predicateSchema.optional(),
  constraints: z.array(predicateSchema).max(32).default([]),
  deadline: z.object({ clock: z.enum(["simulation", "wall"]), at: z.number().finite() }).strict().optional(),
  // Referee input requires a separate trusted integration; cannot be fabricated via this API.
  evaluationAuthority: z.literal("faction_evidence").default("faction_evidence"),
  planningBudget: z.object({
    maxDepth: z.number().int().positive().max(12).default(6),
    maxActiveGoals: z.number().int().positive().max(1000).default(100),
    maxNewGoalsPerRun: z.number().int().positive().max(100).default(12),
    maxReplansPerGoal: z.number().int().positive().max(100).default(10),
    maxPlanningRuns: z.number().int().positive().max(10000).default(100),
  }).default({ maxDepth: 6, maxActiveGoals: 100, maxNewGoalsPerRun: 12, maxReplansPerGoal: 10, maxPlanningRuns: 100 }),
}).strict().superRefine((input, context) => {
  if (input.planningMode === "automatic" && !input.successCriteria) context.addIssue({ code: "custom", path: ["successCriteria"], message: "自动规划仍需要已注册的结构化验收条件" });
  if (new Set(input.assessmentDimensions.map(d => d.id)).size !== input.assessmentDimensions.length) context.addIssue({ code: "custom", path: ["assessmentDimensions"], message: "评估维度标识不能重复" });
});
export const missionReviewSchema = z.object({
  expectedCriterionRevision: z.number().int().positive(),
  dimensionId: z.string().min(1).max(128),
  assessment: z.enum(["supported", "not_yet", "insufficient_evidence"]),
  note: z.string().trim().min(1).max(4000),
}).strict();
export type MissionReviewInput = z.infer<typeof missionReviewSchema>;
export type MissionInput = z.input<typeof missionInputSchema>;
export type Evaluation = { result: "satisfied" | "not_satisfied" | "unknown"; reason: string; evidenceRefs: string[] };
export interface MissionGoal extends z.infer<typeof missionInputSchema> {
  scope: FactionRunScope;
  state: "draft" | "active" | "blocked" | "finalizing" | "succeeded" | "failed" | "cancelled";
  pendingOutcome?: "succeeded" | "failed" | "cancelled";
  criterionRevision: number;
  revision: number;
  planningRuns: number;
  progress: Evaluation;
  dimensionProgress?: Array<{ id: string; evaluation: Evaluation }>;
  reviews?: Array<z.infer<typeof missionReviewSchema> & { recordedAtMs: number; snapshotRef?: string; observedAtMs?: number; source: "operator" }>;

}
export interface MissionEvidence {
  snapshot: RuntimeSnapshot;
  observedAtMs: number;
  nowMs: number;
  simulationTime?: number;
}
type Metric = {
  args: z.ZodType<Record<string, unknown>>;
  read: (args: Record<string, unknown>, evidence: MissionEvidence) => number | string | boolean | undefined;
};

export class MissionEvaluator {
  #metrics = new Map<string, Metric>();
  #windows = new Map<string, { start: number; lastEvidenceAt: number; lastTime: number }>();

  constructor() {
    this.register("entity.state.v1", {
      args: z.object({ instanceId: z.string().min(1), field: z.enum(["status", "mode", "speed", "heading"]) }).strict(),
      read: (args, { snapshot }) => {
        const entity = snapshot.platforms.find((p) => String(p.agentId ?? p.id) === args.instanceId);
        const value = entity?.[String(args.field)];
        return typeof value === "string" || typeof value === "boolean" || (typeof value === "number" && Number.isFinite(value)) ? value : undefined;
      },
    });
    this.register("entities.in_region.v1", {
      args: z.object({
        instanceIds: z.array(z.string().min(1)).min(1).max(1000),
        west: z.number().min(-180).max(180), east: z.number().min(-180).max(180),
        south: z.number().min(-90).max(90), north: z.number().min(-90).max(90),
      }).strict().refine((a) => a.west <= a.east && a.south <= a.north),
      read: (args, { snapshot }) => {
        const ids = [...new Set(args.instanceIds as string[])];
        let count = 0;
        for (const id of ids) {
          const entity = snapshot.platforms.find((p) => String(p.agentId ?? p.id) === id);
          const pos = entity?.position as Record<string, unknown> | undefined;
          if (typeof pos?.lon !== "number" || typeof pos?.lat !== "number" || !Number.isFinite(pos.lon) || !Number.isFinite(pos.lat)) return undefined;
          if (pos.lon >= Number(args.west) && pos.lon <= Number(args.east) && pos.lat >= Number(args.south) && pos.lat <= Number(args.north)) count++;
        }
        return count;
      },
    });
  }

  exportState() { return [...this.#windows.entries()]; }
  restore(windows: ReturnType<MissionEvaluator["exportState"]>) { this.#windows = new Map(windows); }

  /** Trusted extension API. Metric registration is never exposed as an HTTP/LLM tool. */
  register(id: string, metric: Metric): void {
    if (this.#metrics.has(id)) throw new Error(`duplicate metric ${id}`);
    this.#metrics.set(id, metric);
  }

  validate(predicate: Predicate, depth = 0): void {
    if (depth > 12) throw new FactionError("MISSION_CRITERIA_INCOMPLETE", "predicate depth exceeds 12");
    if (predicate.op === "metric") {
      const metric = this.#metrics.get(predicate.metricId);
      if (!metric) throw new FactionError("MISSION_CRITERIA_INCOMPLETE", `unregistered metric ${predicate.metricId}`);
      metric.args.parse(predicate.args);
      if (predicate.compare !== "eq" && typeof predicate.value !== "number") {
        throw new FactionError("MISSION_CRITERIA_INCOMPLETE", "ordered comparisons require a numeric value");
      }
    } else if (predicate.op === "maintain") this.validate(predicate.condition, depth + 1);
    else predicate.items.forEach((p) => this.validate(p, depth + 1));
  }

  requiresSimulation(predicate: Predicate): boolean {
    return predicate.op === "maintain" ? predicate.duration.clock === "simulation" || this.requiresSimulation(predicate.condition)
      : predicate.op === "metric" ? false : predicate.items.some((p) => this.requiresSimulation(p));
  }

  #evidenceMaxAge(predicate: Predicate): number {
    return predicate.op === "metric" ? predicate.maxEvidenceAgeMs : predicate.op === "maintain"
      ? this.#evidenceMaxAge(predicate.condition) : Math.min(...predicate.items.map((p) => this.#evidenceMaxAge(p)));
  }

  reset(key: string): void {
    for (const id of this.#windows.keys()) if (id.startsWith(`${key}/`)) this.#windows.delete(id);
  }

  evaluate(predicate: Predicate, evidence: MissionEvidence, key: string): Evaluation {
    const result = (value: Evaluation["result"], reason: string): Evaluation => ({ result: value, reason, evidenceRefs: [evidence.snapshot.snapshotRef ?? "unversioned"] });
    if (predicate.op === "metric") {
      const metric = this.#metrics.get(predicate.metricId);
      if (!metric || evidence.nowMs < evidence.observedAtMs || evidence.nowMs - evidence.observedAtMs > predicate.maxEvidenceAgeMs) {
        return result("unknown", "EVIDENCE_UNAVAILABLE: stale or missing metric");
      }
      const value = metric.read(metric.args.parse(predicate.args), evidence);
      if (value === undefined || typeof value !== typeof predicate.value) return result("unknown", "EVIDENCE_UNAVAILABLE: missing or incompatible fact");
      const matches = predicate.compare === "eq" ? value === predicate.value
        : predicate.compare === "gte" ? Number(value) >= Number(predicate.value) : Number(value) <= Number(predicate.value);
      return result(matches ? "satisfied" : "not_satisfied", `${predicate.metricId}: ${String(value)} ${predicate.compare} ${String(predicate.value)}`);
    }
    if (predicate.op === "maintain") {
      const child = this.evaluate(predicate.condition, evidence, `${key}/condition`);
      const time = predicate.duration.clock === "simulation" ? evidence.simulationTime : evidence.nowMs / 1000;
      if (child.result !== "satisfied" || time === undefined) {
        this.#windows.delete(`${key}/window`);
        return time === undefined ? result("unknown", "simulation clock unavailable") : child;
      }
      const old = this.#windows.get(`${key}/window`);
      const maxGap = this.#evidenceMaxAge(predicate.condition);
      const start = !old || time < old.lastTime || evidence.observedAtMs - old.lastEvidenceAt > maxGap ? time : old.start;
      this.#windows.set(`${key}/window`, { start, lastEvidenceAt: evidence.observedAtMs, lastTime: time });
      return result(time - start >= predicate.duration.seconds ? "satisfied" : "not_satisfied", `continuous evidence: ${time - start}/${predicate.duration.seconds}s`);
    }
    const children = predicate.items.map((p, i) => this.evaluate(p, evidence, `${key}/${i}`));
    const values = children.map((p) => p.result);
    const state = predicate.op === "all"
      ? values.includes("not_satisfied") ? "not_satisfied" : values.includes("unknown") ? "unknown" : "satisfied"
      : values.includes("satisfied") ? "satisfied" : values.includes("unknown") ? "unknown" : "not_satisfied";
    return { result: state, reason: children.map((p) => p.reason).join("; "), evidenceRefs: [...new Set(children.flatMap((p) => p.evidenceRefs))] };
  }
}

/** Final goal outcomes come from evidence, never from the number of completed child tasks. */
export class MissionGoalStore {
  #goals = new Map<string, MissionGoal>();
  constructor(readonly scope: FactionRunScope, readonly evaluator = new MissionEvaluator()) {}
  restore(goals: MissionGoal[]): void { this.#goals = new Map(structuredClone(goals).map((g) => [g.missionGoalId, g])); }
  invalidate(reason: string): void {
    for (const goal of this.list()) if (!["succeeded", "failed", "cancelled"].includes(goal.state)) {
      this.#put({ ...goal, state: "failed", pendingOutcome: undefined, progress: { result: "unknown", reason, evidenceRefs: [] } });
    }
  }
  list(): MissionGoal[] { return structuredClone([...this.#goals.values()]); }
  get(id: string): MissionGoal {
    const goal = this.#goals.get(id);
    if (!goal) throw new FactionError("MISSION_NOT_FOUND", id);
    return structuredClone(goal);
  }
  create(input: MissionInput): MissionGoal {
    const parsed = missionInputSchema.parse(input);
    if (this.#goals.has(parsed.missionGoalId)) throw new FactionError("MISSION_ALREADY_EXISTS", parsed.missionGoalId);
    for (const predicate of [...(parsed.successCriteria ? [parsed.successCriteria] : []), ...parsed.constraints, ...(parsed.failureCriteria ? [parsed.failureCriteria] : []), ...parsed.assessmentDimensions.flatMap(d => d.criterion ? [d.criterion] : [])]) this.evaluator.validate(predicate);
    const goal: MissionGoal = { ...parsed, planningMode: parsed.planningMode ?? (parsed.successCriteria ? "automatic" : "review_only"), scope: { ...this.scope }, state: "draft", criterionRevision: 1, revision: 1, planningRuns: 0,
      progress: { result: "unknown", reason: "not evaluated", evidenceRefs: [] } };
    this.#goals.set(goal.missionGoalId, goal);
    return this.get(goal.missionGoalId);
  }
  activate(id: string, simulationClockAvailable: boolean): MissionGoal {
    const goal = this.get(id);
    if (goal.state !== "draft") throw new FactionError("MISSION_STATE_CONFLICT", goal.state);
    if (!simulationClockAvailable && (goal.deadline?.clock === "simulation" ||
      [...(goal.successCriteria ? [goal.successCriteria] : []), ...goal.constraints, ...(goal.failureCriteria ? [goal.failureCriteria] : [])].some((p) => this.evaluator.requiresSimulation(p)))) {
      throw new FactionError("EVIDENCE_UNAVAILABLE", "mission requires a simulation clock");
    }
    goal.state = "active";
    this.#put(goal);
    return this.get(id);
  }
  revise(id: string, expectedRevision: number, input: MissionInput): MissionGoal {
    const old = this.get(id);
    if (old.revision !== expectedRevision || ["succeeded", "failed", "cancelled"].includes(old.state)) throw new FactionError("MISSION_REVISION_CONFLICT", id);
    if (input.missionGoalId !== id) throw new FactionError("MISSION_REVISION_CONFLICT", "cannot change identity");
    const parsed = missionInputSchema.parse(input);
    for (const predicate of [...(parsed.successCriteria ? [parsed.successCriteria] : []), ...parsed.constraints, ...(parsed.failureCriteria ? [parsed.failureCriteria] : []), ...parsed.assessmentDimensions.flatMap(d => d.criterion ? [d.criterion] : [])]) this.evaluator.validate(predicate);
    this.evaluator.reset(id);
    // Re-activation validates any newly introduced clock/metric requirements.
    this.#put({ ...old, ...parsed, successCriteria: parsed.successCriteria,
      planningMode: parsed.planningMode ?? (parsed.successCriteria ? "automatic" : "review_only"),
      failureCriteria: parsed.failureCriteria, deadline: parsed.deadline,
      state: "draft", pendingOutcome: undefined, criterionRevision: old.criterionRevision + 1, planningRuns: 0,
      dimensionProgress: [], progress: { result: "unknown", reason: "not evaluated", evidenceRefs: [] } });
    return this.get(id);
  }
  review(id: string, raw: z.infer<typeof missionReviewSchema>, evidence?: { snapshotRef?: string; observedAtMs: number }): MissionGoal {
    const input = missionReviewSchema.parse(raw), goal = this.get(id);
    if (goal.criterionRevision !== input.expectedCriterionRevision || ["succeeded", "failed", "cancelled"].includes(goal.state)) throw new FactionError("MISSION_REVISION_CONFLICT", id);
    if (!goal.assessmentDimensions?.some(d => d.id === input.dimensionId)) throw new FactionError("MISSION_DIMENSION_NOT_FOUND", input.dimensionId);
    goal.reviews = [...(goal.reviews ?? []), { ...input, ...evidence, recordedAtMs: Date.now(), source: "operator" as const }].slice(-100);
    this.#put(goal); return this.get(id);
  }
  cancel(id: string): MissionGoal {
    const goal = this.get(id);
    if (["succeeded", "failed", "cancelled"].includes(goal.state)) return goal;
    this.#put({ ...goal, state: "finalizing", pendingOutcome: "cancelled" });
    return this.get(id);
  }
  reservePlanningRun(id: string): MissionGoal {
    const goal = this.get(id);
    if (goal.state !== "active" || goal.planningMode === "review_only" || (goal.planningMode === "automatic" && !goal.successCriteria)) throw new FactionError("MISSION_STATE_CONFLICT", goal.state);
    if (goal.planningRuns >= goal.planningBudget.maxPlanningRuns) {
      this.#put({ ...goal, state: "blocked", progress: { result: "not_satisfied", reason: "PLANNING_BUDGET_EXHAUSTED", evidenceRefs: [] } });
      throw new FactionError("PLANNING_BUDGET_EXHAUSTED", id);
    }
    this.#put({ ...goal, planningRuns: goal.planningRuns + 1 });
    return this.get(id);
  }
  evaluate(id: string, evidence: MissionEvidence, hasInFlight: boolean): MissionGoal {
    const goal = this.get(id);
    if (["draft", "succeeded", "failed", "cancelled"].includes(goal.state)) return goal;
    if (goal.pendingOutcome === "cancelled") {
      if (!hasInFlight) this.#put({ ...goal, state: "cancelled" });
      return this.get(id);
    }
    goal.dimensionProgress = (goal.assessmentDimensions ?? []).map(d => ({ id: d.id, evaluation: d.criterion
      ? this.evaluator.evaluate(d.criterion, evidence, `${id}/dimension/${d.id}`)
      : { result: "unknown", reason: "尚未绑定可验证证据，等待人工评估", evidenceRefs: [] } }));
    const success: Evaluation = goal.successCriteria ? this.evaluator.evaluate(goal.successCriteria, evidence, `${id}/success`)
      : { result: "unknown", reason: "任务级目标尚无整体机器验收条件，等待人工评估", evidenceRefs: [] };
    const failure = goal.failureCriteria ? this.evaluator.evaluate(goal.failureCriteria, evidence, `${id}/failure`) : undefined;
    const constraints = goal.constraints.map((p, i) => this.evaluator.evaluate(p, evidence, `${id}/constraint/${i}`));
    const deadlineTime = goal.deadline?.clock === "simulation" ? evidence.simulationTime : evidence.nowMs / 1000;
    const expired = goal.deadline && deadlineTime !== undefined && deadlineTime >= goal.deadline.at;
    const failed = goal.pendingOutcome === "failed" || expired || failure?.result === "satisfied" || constraints.some((c) => c.result === "not_satisfied");
    const unknown = failure?.result === "unknown" || constraints.some((c) => c.result === "unknown") || (goal.deadline && deadlineTime === undefined);
    goal.progress = unknown && !failed ? { result: "unknown", reason: "EVIDENCE_UNAVAILABLE: failure/constraint/deadline evidence", evidenceRefs: success.evidenceRefs } : success;
    if (failed || (goal.planningMode === "automatic" && !unknown && success.result === "satisfied")) {
      const outcome = failed ? "failed" : "succeeded";
      // A separate evaluation after entering finalizing provides the completion barrier.
      const finalize = goal.state === "finalizing" && goal.pendingOutcome === outcome && !hasInFlight;
      goal.state = finalize ? outcome : "finalizing";
      goal.pendingOutcome = outcome;
    } else {
      goal.pendingOutcome = undefined;
      goal.state = goal.planningMode !== "automatic" || !goal.successCriteria ? "active" : goal.progress.result === "unknown" || goal.planningRuns >= goal.planningBudget.maxPlanningRuns ? "blocked" : "active";
    }
    this.#put(goal);
    return this.get(id);
  }
  #put(goal: MissionGoal): void { this.#goals.set(goal.missionGoalId, { ...goal, revision: goal.revision + 1 }); }
}
