import { vi } from "vitest";
import { createAgentContract } from "./taskgoal-fakes.js";
import { runtimeSnapshotSchema } from "../../src/schemas/runtime.js";
import { executorContractSchema, executorCatalogResponseSchema } from "../../src/control-plane/agent-command.js";
import { taskGoalPatchSchema } from "../../src/runtime/task-goal-types.js";
import type { Predicate } from "../../src/runtime/mission-goal.js";
import { battleStartSchema } from "../../src/runtime/battle-runtime.js";

import type { FactionDefinition } from "../../src/runtime/faction-registry.js";

export const definitions: FactionDefinition[] = [
  { factionId: "camp-r", displayName: "红方", engineIffCodes: ["R"], relations: { "camp-b": "hostile" as const } },
  { factionId: "camp-b", displayName: "蓝方", engineIffCodes: ["B"], relations: { "camp-r": "hostile" as const } },
];
export const scope = { recordSig: "record", battleRunId: "battle", factionId: "camp-r", runtimeSessionId: "session", controllerEpoch: 1 };
export const criterion: Predicate = { op: "metric", metricId: "entity.state.v1", args: { instanceId: "r1", field: "status" }, compare: "eq", value: "arrived", maxEvidenceAgeMs: 5000 };
export const mission = { missionGoalId: "mission", objective: "到达集合点", successCriteria: criterion };
export function snapshot() {
  return runtimeSnapshotSchema.parse({ recordSig: "record", snapshotRef: "s1", tickTime: 1,
    platforms: [{ agentId: "r1", iffcode: "R", status: "moving", position: { lon: 0, lat: 0 } },
      { agentId: "b1", iffcode: "B", status: "moving", secretPlan: "blue-secret" }],
    targets: [{ targetId: "seen", sourceAgentId: "r1", position: { lon: 1, lat: 1 }, secretTruth: "secret" },
      { targetId: "hidden", sourceAgentId: "b1", position: { lon: 99, lat: 99 } }],
  });
}
export function planner(factionId = "camp-r") {
  return { ...createAgentContract({ agentId: "planner", authorityLevel: "supervisor", missionScope: ["*"],
    inputPolicy: { worldState: ["*"], events: ["*"], taskGoals: "all", executorCatalog: ["*"], memory: "session" } }), factionId };
}
export function contract(actor = "r1") {
  return executorContractSchema.parse({ contractId: `contract-${actor}`, contractVersion: 1, executorId: `move-${actor}`, agentId: actor,
    name: "move", actionKeyword: "move", dynKeyword: "move", dynMode: 0,
    dispatch: { kind: "direct", directCapable: true }, invocation: { kind: "one_shot", idempotency: "command_id", concurrency: "exclusive", retryPolicy: { agentMayRetry: false, retryRequiresNewCommandId: false } },
    paramSchema: { type: "object", properties: { speed: { type: "number" } }, additionalProperties: false },
    paramMapping: { orderedParams: ["speed"] }, riskLevel: "low", resourceBinding: { resourceIds: [`agent:${actor}`] },
  });
}
export function catalog() {
  return executorCatalogResponseSchema.parse({ catalogVersion: "c1", etag: "e1", view: "flat", executors: ["r1", "b1"].map((actor) => ({
    executorId: `move-${actor}`, agentId: actor, name: "move", actionKeyword: "move", availability: { available: true }, invocationKind: "one_shot", riskLevel: "low", contractRef: `contract-${actor}`,
  })) });
}
export function patch(id = "task", extra = {}) {
  return taskGoalPatchSchema.parse({ op: "create", kind: "milestone", taskGoalId: id, parentGlobalGoalId: "mission", ownerAgentId: "planner",
    authorityLevel: "supervisor", objective: "抵达集合点", executorId: "", successCriteria: criterion, decompositionStatus: "sealed",
    trigger: { type: "immediate" }, sourceAgentRunId: "run", reason: "advance mission", ...extra });
}
export function battleInput() { return battleStartSchema.parse({ recordSig: "record", factions: definitions, agents: [planner(), planner("camp-b")], autoTick: false }); }
export function gateway() {
  return {
    getSnapshot: vi.fn(async () => snapshot()), getExecutorCatalog: vi.fn(async () => catalog()),
    getExecutorContract: vi.fn(async (id: string) => contract(id.replace("move-", ""))),
    getCapabilities: vi.fn(async () => ({})), getCommandSchema: vi.fn(async () => ({})),
    dispatchBatch: vi.fn(), submitAgentCommand: vi.fn(), auditTick: vi.fn(async () => ({})),
    subscribeEvents: vi.fn(() => ({ close: vi.fn() })), healthCheck: vi.fn(async () => ({ ok: true })), close: vi.fn(),
  };
}
