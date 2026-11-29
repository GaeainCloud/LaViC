// MIR-162 Phase 2 tests: RA-PLAN-001, RA-PLAN-002, RA-PLAN-003
import { describe, it, expect } from "vitest";
import { PlanReducer, createInitialPlan } from "../../src/blackboard/plan-reducer.js";
import type { MissionPlanPatch } from "../../src/blackboard/plan-reducer.js";
import { FactStore } from "../../src/blackboard/store.js";

function makePatch(overrides: Partial<MissionPlanPatch> = {}): MissionPlanPatch {
  return {
    patchId: "patch-1",
    basePlanRevision: 1,
    baseSnapshotTick: 1,
    authorAgentId: "slow-agent",
    reason: "test",
    ops: [{ op: "set", path: "/engagement/salvoSizePerTarget", value: 2 }],
    ...overrides,
  };
}

describe("PlanReducer", () => {
  // RA-PLAN-001: apply set patch
  it("RA-PLAN-001: apply set patch produces new revision", () => {
    const store = new FactStore();
    const plan = createInitialPlan("test-plan", 1, { goals: [] });
    const reducer = new PlanReducer(store, plan, 1);

    const patch = makePatch();
    const result = reducer.applyPatch(patch);

    expect(result.applied).toBe(true);
    if (result.applied) {
      expect(result.newRevision).toBe(2);
    }
    expect(reducer.activePlanRevision).toBe(2);
    expect(reducer.activePlan.policy).toEqual({ engagement: { salvoSizePerTarget: 2 } });
  });

  // RA-PLAN-002: reject expired baseRevision
  it("RA-PLAN-002: reject patch with stale baseRevision", () => {
    const store = new FactStore();
    const plan = createInitialPlan("test-plan", 1, { goals: [] });
    const reducer = new PlanReducer(store, plan, 1);

    // Apply first patch → revision 2
    reducer.applyPatch(makePatch({ patchId: "p1" }));

    // Try to apply patch with old baseRevision (1, not 2)
    const stalePatch = makePatch({ patchId: "p2", basePlanRevision: 1 });
    const result = reducer.applyPatch(stalePatch);

    expect(result.applied).toBe(false);
    expect(reducer.activePlanRevision).toBe(2); // unchanged
  });

  // RA-PLAN-003: reject expired snapshot tick
  it("RA-PLAN-003: reject patch with stale baseSnapshotTick", () => {
    const store = new FactStore();
    const plan = createInitialPlan("test-plan", 1, { goals: [] });
    const reducer = new PlanReducer(store, plan, 20, 5); // maxStaleTicks=5

    // Patch based on tick 10, current tick is 20 (10 ticks old, > 5 max)
    const stalePatch = makePatch({ baseSnapshotTick: 10 });
    const result = reducer.applyPatch(stalePatch);

    expect(result.applied).toBe(false);
    if (!result.applied) {
      expect(result.reason).toContain("stale");
    }
  });
});
