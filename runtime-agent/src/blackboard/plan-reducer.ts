// ---------------------------------------------------------------------------
// MIR-162 Phase 2 — Plan revision + slow patch closed loop
// ---------------------------------------------------------------------------

import type { BlackboardStore } from "./store.js";

export type PlanPatchOp =
  | { op: "set"; path: string; value: unknown }
  | { op: "add"; path: string; value: unknown }
  | { op: "remove"; path: string };

export interface MissionPlanPatch {
  patchId: string;
  basePlanRevision: number;
  baseSnapshotTick: number;
  authorAgentId: string;
  reason: string;
  ops: PlanPatchOp[];
}

export interface ActivePlan {
  planId: string;
  revision: number;
  goals: Array<{ id: string; state: string; data?: Record<string, unknown> }>;
  policy: Record<string, unknown>;
  lastUpdatedTick: number;
}

export type PlanPatchResult =
  | { applied: true; newRevision: number }
  | { applied: false; reason: string };

/**
 * Reducer that validates and applies MissionPlanPatch to an ActivePlan.
 * Writes plan.revision or plan.patch.rejected facts to the blackboard.
 */
export class PlanReducer {
  #store: BlackboardStore;
  #activePlan: ActivePlan;
  #currentTick: number;
  #maxStaleTicks: number;

  constructor(
    store: BlackboardStore,
    initialPlan: ActivePlan,
    currentTick: number,
    maxStaleTicks = 100,
  ) {
    this.#store = store;
    this.#activePlan = initialPlan;
    this.#currentTick = currentTick;
    this.#maxStaleTicks = maxStaleTicks;

    // Write initial plan.revision fact
    this.#store.appendFact({
      factType: "plan.revision",
      region: "plan",
      key: "active",
      tickId: currentTick,
      simTime: 0,
      source: "runtime",
      provenance: {},
      value: { ...initialPlan },
    });
  }

  get activePlan(): Readonly<ActivePlan> {
    return this.#activePlan;
  }

  get activePlanRevision(): number {
    return this.#activePlan.revision;
  }

  updateTick(currentTick: number): void {
    this.#currentTick = currentTick;
  }

  applyPatch(patch: MissionPlanPatch): PlanPatchResult {
    // MIR-162 rule 1: basePlanRevision must match active
    if (patch.basePlanRevision !== this.#activePlan.revision) {
      this.#writeRejected(patch, `basePlanRevision mismatch: ${patch.basePlanRevision} !== ${this.#activePlan.revision}`);
      return { applied: false, reason: "basePlanRevision mismatch" };
    }

    // MIR-162 rule 2: baseSnapshotTick must not be too stale
    const age = this.#currentTick - patch.baseSnapshotTick;
    if (age > this.#maxStaleTicks) {
      this.#writeRejected(patch, `snapshot stale: tick ${patch.baseSnapshotTick} is ${age} ticks old (max ${this.#maxStaleTicks})`);
      return { applied: false, reason: "snapshot stale" };
    }

    // Apply ops
    const newPolicy = { ...this.#activePlan.policy };
    for (const op of patch.ops) {
      this.#applyOp(newPolicy, op);
    }

    const newRevision = this.#activePlan.revision + 1;
    this.#activePlan = {
      ...this.#activePlan,
      revision: newRevision,
      policy: newPolicy,
      lastUpdatedTick: this.#currentTick,
    };

    // Write plan.revision fact
    this.#store.appendFact({
      factType: "plan.revision",
      region: "plan",
      key: "active",
      tickId: this.#currentTick,
      simTime: 0,
      source: "slow-agent",
      provenance: { agentId: patch.authorAgentId, baseRevision: patch.basePlanRevision },
      value: {
        planId: this.#activePlan.planId,
        planVersion: newRevision,
        goals: this.#activePlan.goals,
        policy: newPolicy,
        patchId: patch.patchId,
        patchReason: patch.reason,
        patchOps: patch.ops,
      },
    });

    return { applied: true, newRevision };
  }

  #writeRejected(patch: MissionPlanPatch, reason: string): void {
    this.#store.appendFact({
      factType: "plan.patch",
      region: "plan",
      key: `patch_${patch.patchId}`,
      tickId: this.#currentTick,
      simTime: 0,
      source: "runtime",
      provenance: { agentId: patch.authorAgentId, baseRevision: patch.basePlanRevision },
      value: {
        patchId: patch.patchId,
        reason,
        rejected: true,
        ops: patch.ops,
      },
    });
  }

  #applyOp(policy: Record<string, unknown>, op: PlanPatchOp): void {
    const path = op.path.replace(/^\/+/, "");
    switch (op.op) {
      case "set":
        this.#setPath(policy, path, op.value);
        break;
      case "add":
        this.#addPath(policy, path, op.value);
        break;
      case "remove":
        this.#removePath(policy, path);
        break;
    }
  }

  #setPath(obj: Record<string, unknown>, path: string, value: unknown): void {
    const parts = path.split("/");
    let current: Record<string, unknown> = obj;
    for (let i = 0; i < parts.length - 1; i++) {
      const part = parts[i];
      if (!part) continue;
      if (!(part in current) || typeof current[part] !== "object") {
        current[part] = {};
      }
      current = current[part] as Record<string, unknown>;
    }
    const last = parts[parts.length - 1];
    if (last) current[last] = value;
  }

  #addPath(obj: Record<string, unknown>, path: string, value: unknown): void {
    const parts = path.split("/");
    let current: Record<string, unknown> = obj;
    for (let i = 0; i < parts.length - 1; i++) {
      const part = parts[i];
      if (!part) continue;
      if (!(part in current) || typeof current[part] !== "object") {
        current[part] = {};
      }
      current = current[part] as Record<string, unknown>;
    }
    const last = parts[parts.length - 1];
    if (last) {
      const arr = current[last];
      if (Array.isArray(arr)) {
        arr.push(value);
      } else {
        current[last] = [value];
      }
    }
  }

  #removePath(obj: Record<string, unknown>, path: string): void {
    const parts = path.split("/");
    let current: Record<string, unknown> = obj;
    for (let i = 0; i < parts.length - 1; i++) {
      const part = parts[i];
      if (!part) continue;
      if (!(part in current)) return;
      current = current[part] as Record<string, unknown>;
    }
    const last = parts[parts.length - 1];
    if (last) delete current[last];
  }
}

/** Create initial ActivePlan from scenario plan data */
export function createInitialPlan(
  planId: string,
  tickId: number,
  data: Record<string, unknown> = {},
): ActivePlan {
  const goals = Array.isArray(data.goals)
    ? (data.goals as Array<Record<string, unknown>>).map((g) => ({
        id: String(g.id ?? ""),
        state: String(g.state ?? "pending"),
        data: g as Record<string, unknown>,
      }))
    : [];
  return {
    planId: String(planId),
    revision: 1,
    goals,
    policy: (data.policy ?? {}) as Record<string, unknown>,
    lastUpdatedTick: tickId,
  };
}
