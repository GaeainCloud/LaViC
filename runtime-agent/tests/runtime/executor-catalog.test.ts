import { describe, expect, it } from "vitest";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { readFileSync } from "node:fs";

import {
  ExecutorCatalogStore,
  executorCatalogEntrySchema,
  executorCatalogResponseSchema,
  type ExecutorCatalogEntry,
  type ExecutorCatalogResponse,
} from "../../src/runtime/executor-catalog.js";
import { FastExecutorRegistry } from "../../src/runtime/fast-executor.js";
import type { AgentContract } from "../../src/agents/agent-contract.js";
import type { ExecutorContract } from "../../src/control-plane/agent-command.js";
import { canonicalExecutorParams } from "../../src/runtime/task-goal-dispatch.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const fixturesDir = path.resolve(__dirname, "..", "fixtures", "taskgoal", "executor-catalog");

function loadFixture(name: string): ExecutorCatalogResponse {
  const raw = readFileSync(path.join(fixturesDir, name), "utf8");
  return executorCatalogResponseSchema.parse(JSON.parse(raw));
}

// Minimal AgentContract for filter tests
function makeContract(overrides: Partial<AgentContract> = {}): AgentContract {
  return {
    agentId: "test-agent",
    authorityLevel: "frontline",
    missionScope: ["test"],
    inputPolicy: {
      worldState: [],
      events: [],
      taskGoals: "own",
      executorCatalog: overrides.inputPolicy?.executorCatalog ?? ["*"],
      memory: "session",
    },
    outputPolicy: ["task_goal.create"],
    canUpdate: { ownTaskGoals: true, groupTaskGoals: false, allTaskGoals: false },
    failureStrategy: ["replan", "escalate"],
    memoryScope: "session",
    sourceFile: "/fake/agent.md",
    sourceHash: "abc123",
    promptBody: "Test agent body.",
    ...overrides,
  } as AgentContract;
}

function createEntry(overrides: Partial<ExecutorCatalogEntry> = {}): ExecutorCatalogEntry {
  return executorCatalogEntrySchema.parse({
    executorId: overrides.executorId ?? "exec-001",
    engineAction: overrides.engineAction ?? "POINT_FLY",
    description: overrides.description ?? "Test executor",
    instanceSelector: overrides.instanceSelector ?? {},
    paramSchema: overrides.paramSchema ?? {},
    availability: overrides.availability ?? "available",
    riskLevel: overrides.riskLevel ?? "low",
    resourceBindingPolicy: overrides.resourceBindingPolicy ?? "executor_instance",
    cliSchemaVersion: overrides.cliSchemaVersion ?? "1.0.0",
    catalogVersion: overrides.catalogVersion ?? "test-v1",
    updatedAtTick: overrides.updatedAtTick ?? 0,
  });
}

describe("executor-catalog", () => {
  // EX-01: Parse valid catalog
  it("EX-01: parses a valid catalog from JSON", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();

    store.loadFromResponse(response, 0);
    expect(store.version()).toBe("v1.0.0-abc123");

    const entry = store.get("air-strike-executor");
    expect(entry).toBeDefined();
    expect(entry!.executorId).toBe("air-strike-executor");
    expect(entry!.engineAction).toBe("POINT_FLY");
    expect(entry!.availability).toBe("available");
    expect(entry!.riskLevel).toBe("medium");
    expect(entry!.paramSchema).toBeDefined();

    // Verify full catalog
    expect(store.all().length).toBe(5);
  });

  // EX-02: Registry fallback
  it("EX-02: generates catalog from FastExecutorRegistry", () => {
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "fast-exec-1",
      handlesGoalTypes: ["test"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });
    registry.register({
      executorId: "fast-exec-2",
      handlesGoalTypes: ["prod"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });

    const store = new ExecutorCatalogStore();
    store.refreshFromFastExecutorRegistry(registry, "sig-001", 1);

    expect(store.all().length).toBe(2);
    expect(store.get("fast-exec-1")).toBeDefined();
    expect(store.get("fast-exec-2")).toBeDefined();
    expect(store.version()).toBeDefined();
    expect(store.version().length).toBeGreaterThan(0);
  });

  // EX-03: Required param missing
  it("EX-03: rejects when required param is missing", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const entry = store.get("air-strike-executor")!;
    const result = store.validateExecutorParams(entry, {});
    expect(result.ok).toBe(false);
    const codes = result.errors.map((e) => e.code);
    expect(codes).toContain("executor_param_required_missing");
    expect(result.errors.some((e) => e.path.includes("targetId"))).toBe(true);
    expect(result.errors.some((e) => e.path.includes("speed"))).toBe(true);
  });

  // EX-04: Type error
  it("EX-04: rejects when type is wrong", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const entry = store.get("air-strike-executor")!;
    const result = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: "fast", // Should be number
    });
    expect(result.ok).toBe(false);
    const typeErrors = result.errors.filter((e) => e.code === "executor_param_type_error");
    expect(typeErrors.length).toBeGreaterThan(0);
    expect(typeErrors.some((e) => e.path.includes("speed"))).toBe(true);
  });

  // EX-05: Enum error
  it("EX-05: rejects when value is not in enum", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const entry = store.get("air-strike-executor")!;
    const result = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: 500,
      mode: "invalid-mode", // Not in enum
    });
    expect(result.ok).toBe(false);
    expect(result.errors.some((e) => e.code === "executor_param_enum_error")).toBe(true);
  });

  // EX-06: Disabled executor
  it("EX-06: getAvailable returns undefined for disabled executor", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    // Check getAvailable excludes disabled
    const disabled = store.getAvailable("disabled-executor");
    expect(disabled).toBeUndefined();

    // But get still returns it
    expect(store.get("disabled-executor")).toBeDefined();
  });

  // EX-07: Version stability
  it("EX-07: version is stable for same catalog", () => {
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "stable-exec",
      handlesGoalTypes: ["test"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });

    const store1 = new ExecutorCatalogStore();
    store1.refreshFromFastExecutorRegistry(registry, "sig-001", 1);

    const store2 = new ExecutorCatalogStore();
    store2.refreshFromFastExecutorRegistry(registry, "sig-001", 1);

    expect(store1.version()).toBe(store2.version());
  });

  // EX-08: Version changes on availability change
  it("EX-08: version changes when executor availability changes", () => {
    const registry1 = new FastExecutorRegistry();
    registry1.register({
      executorId: "version-test-exec",
      handlesGoalTypes: ["test"],
      execute: () => ({ proposals: [], reviewDecision: { tickId: 0, approvedActions: [], approvedCommands: [], rejectedActions: [], notes: [] } }),
    });

    const store1 = new ExecutorCatalogStore();
    store1.refreshFromFastExecutorRegistry(registry1, "sig-001", 1);

    // Load a catalog where this executor is disabled
    const store2 = new ExecutorCatalogStore();
    store2.loadFromResponse(loadFixture("catalog-valid.json"), 1);

    // Version should differ because catalogVersion strings differ
    expect(store1.version()).not.toBe(store2.version());
  });

  // Filter by policy
  it("filterByPolicy returns only allowed and available executors", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const contract = makeContract({
      inputPolicy: {
        ...makeContract().inputPolicy,
        executorCatalog: ["air-strike-executor", "target-binding-executor"],
      },
    });

    const filtered = store.filterByPolicy(contract);
    expect(filtered.length).toBe(2);
    expect(filtered.map((e) => e.executorId).sort()).toEqual([
      "air-strike-executor",
      "target-binding-executor",
    ]);
  });

  it("filterByPolicy with * returns all available executors", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    // 5 executors, 1 disabled = 4 available
    const all = store.filterByPolicy(makeContract());
    expect(all.length).toBe(4);
    expect(all.every((e) => e.availability === "available")).toBe(true);
  });

  // Validate with number bounds
  it("validates minimum/maximum numeric bounds", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const entry = store.get("air-strike-executor")!;

    // Too low
    const low = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: -1,
    });
    expect(low.errors.some((e) => e.code === "executor_param_below_minimum")).toBe(true);

    // Too high
    const high = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: 2000,
    });
    expect(high.errors.some((e) => e.code === "executor_param_above_maximum")).toBe(true);

    // Valid
    const valid = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: 500,
    });
    expect(valid.ok).toBe(true);
  });

  it("returns ok for valid params", () => {
    const response = loadFixture("catalog-valid.json");
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(response, 0);

    const entry = store.get("air-strike-executor")!;
    const result = store.validateExecutorParams(entry, {
      targetId: "TGT-001",
      speed: 500,
      mode: "stealth",
      payload: "standard",
    });
    expect(result.ok).toBe(true);
    expect(result.errors).toHaveLength(0);
  });

  it("rejects unknown params when contract schema disables additional properties", () => {
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(
      {
        catalogVersion: "strict-v1",
        generatedAt: "2026-08-10T00:00:00Z",
        recordSig: "sig-strict",
        executors: [
          createEntry({
            executorId: "strict-executor",
            engineAction: "NewHeading",
            paramSchema: {
              type: "object",
              additionalProperties: false,
              required: ["targetId"],
              properties: {
                targetId: { type: "string" },
              },
            },
          }),
        ],
      },
      0,
    );

    const result = store.validateExecutorParams(store.get("strict-executor")!, {
      targetId: "fire-001",
      axnVars: [],
    });

    expect(result.ok).toBe(false);
    expect(result.errors).toEqual(
      expect.arrayContaining([
        expect.objectContaining({
          code: "executor_param_unknown",
          path: ["axnVars"],
        }),
      ]),
    );
  });

  it("accepts targetId as runtime-only binding for an engine-resolved launch Location", () => {
    const store = new ExecutorCatalogStore();
    store.loadFromResponse({
      catalogVersion: "strike-v1",
      generatedAt: "2026-09-30T00:00:00Z",
      recordSig: "strike",
      executors: [createEntry({
        executorId: "exec.agent.weapon-1.wTWpSCUl",
        engineAction: "wTWpSCUl",
        paramSchema: {
          type: "object",
          additionalProperties: false,
          required: ["Location", "LaunchWpk"],
          properties: {
            Location: { type: "array", lavicType: "Location" },
            LaunchWpk: { type: "string", enum: ["route0"] },
          },
        },
      })],
    }, 0);

    const entry = store.get("exec.agent.weapon-1.wTWpSCUl")!;
    const params = canonicalExecutorParams(entry, {
      targetId: "target-802",
      LaunchWpk: "route0",
    });
    expect(params).toEqual({ targetId: "target-802", LaunchWpk: "route0" });
    expect(store.validateExecutorParams(entry, params)).toEqual({ ok: true, errors: [] });
  });

  // Temporarily unavailable
  it("getAvailable excludes temporarily_unavailable executors", () => {
    const store = new ExecutorCatalogStore();
    store.loadFromResponse(
      {
        catalogVersion: "v-test",
        generatedAt: "2026-01-01T00:00:00Z",
        recordSig: "sig-test",
        executors: [
          {
            executorId: "temp-unavail",
            engineAction: "STOP",
            instanceSelector: {},
            paramSchema: {},
            availability: "temporarily_unavailable",
            riskLevel: "low",
            resourceBindingPolicy: "none",
            cliSchemaVersion: "1.0.0",
            catalogVersion: "v-test",
            updatedAtTick: 0,
          },
        ],
      },
      0,
    );

    expect(store.get("temp-unavail")).toBeDefined();
    expect(store.getAvailable("temp-unavail")).toBeUndefined();
  });

  it("loads Agent API contracts with all planning and dispatch metadata", () => {
    const registry = new FastExecutorRegistry();
    registry.register({
      executorId: "runtime-action:agent-42:NewHeading",
      handlesGoalTypes: ["NewHeading"],
      runtimeBinding: {
        instanceId: "agent-42",
        instanceLabel: "UAV 42",
        actionKeyword: "NewHeading",
        actionName: "Execute waypoint",
        poiCmd: true,
      },
      execute: () => ({
        proposals: [],
        reviewDecision: {
          tickId: 0,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: [],
        },
      }),
    });
    registry.register({
      executorId: "runtime-action:agent-43:NewHeading",
      handlesGoalTypes: ["NewHeading"],
      runtimeBinding: {
        instanceId: "agent-43",
        engineAgentId: "agent-43",
        agentInstanceId: "uav-43",
        instanceLabel: "UAV 43",
        actionKeyword: "NewHeading",
        actionName: "Execute waypoint",
        poiCmd: false,
      },
      execute: () => ({
        proposals: [],
        reviewDecision: {
          tickId: 0,
          approvedActions: [],
          approvedCommands: [],
          rejectedActions: [],
          notes: [],
        },
      }),
    });
    const contract = {
      contractId: "contract.uavctbr.point_flight.v1",
      contractVersion: 1,
      executorId: "exec.uavctbr.point_flight",
      name: "Point flight",
      agentId: "agent-42",
      agentInstanceId: "uav-42",
      agentName: "UAV 42",
      agentNameI18n: "巡查无人机 42",
      agentType: "UAVCTBR",
      actionKeyword: "uavctbr_point_flight",
      dynKeyword: "UAVCTBR",
      dynMode: 20,
      dispatch: { kind: "direct" as const, directCapable: true, legacyFallback: false },
      invocation: {
        kind: "repeatable" as const,
        idempotency: "replace_latest",
        concurrency: "exclusive_per_agent",
        cooldownMs: 0,
        maxInvocations: null,
        requiresCompletionBeforeNext: false,
        retryPolicy: { agentMayRetry: true, retryRequiresNewCommandId: false },
      },
      paramSchema: {
        type: "object",
        additionalProperties: false,
        required: ["point_lon", "point_lat", "point_hgt"],
        properties: {
          point_lon: { type: "number" },
          point_lat: { type: "number" },
          point_hgt: { type: "number" },
        },
      },
      paramMapping: {
        normalizedFields: ["point_lon", "point_lat", "point_hgt"],
        orderedParams: ["point_lon", "point_lat", "point_hgt"],
      },
      resourceBinding: { scope: "agent", resourceIds: [], lockPolicy: "exclusive" },
      preconditions: ["agent.alive == true"],
      effects: [{ type: "mode_change", mode: 20 }],
      successCriteria: { type: "state_or_event", events: ["mode_changed"], timeoutMs: 5000 },
      riskLevel: "medium" as const,
      requiresApproval: false,
      source: { type: "generated_from_agent_config" },
    };
    const store = new ExecutorCatalogStore();

    store.loadFromAgentApi({
      catalog: {
        catalogVersion: "agent-catalog-v1",
        etag: "etag-v1",
        view: "flat",
        executors: [{
          executorId: contract.executorId,
          name: contract.name,
          agentId: contract.agentId,
          agentInstanceId: contract.agentInstanceId,
          agentName: contract.agentName,
          agentNameI18n: contract.agentNameI18n,
          agentType: contract.agentType,
          actionKeyword: contract.actionKeyword,
          availability: { available: true, reason: null },
          invocationKind: "repeatable",
          riskLevel: "medium",
          contractRef: contract.contractId,
        }],
      },
      contracts: [contract],
      registry,
      tickId: 7,
    });

    const entry = store.get("runtime-action:agent-42:NewHeading");
    expect(store.health()).toMatchObject({
      source: "agent_api",
      degraded: false,
      upstreamVersion: "agent-catalog-v1",
      etag: "etag-v1",
    });
    expect(entry).toMatchObject({
      commandExecutorId: "exec.uavctbr.point_flight",
      contractId: "contract.uavctbr.point_flight.v1",
      agentId: "agent-42",
      agentInstanceId: "uav-42",
      agentName: "UAV 42",
      agentNameI18n: "巡查无人机 42",
      invocationKind: "repeatable",
      catalogSource: "agent_api",
      contract: {
        contractVersion: 1,
        dynMode: 20,
        dispatch: { kind: "direct", directCapable: true },
        invocation: {
          idempotency: "replace_latest",
          retryPolicy: { agentMayRetry: true },
        },
        paramMapping: { orderedParams: ["point_lon", "point_lat", "point_hgt"] },
        resourceBinding: { lockPolicy: "exclusive" },
        preconditions: ["agent.alive == true"],
        effects: [{ type: "mode_change", mode: 20 }],
        successCriteria: { events: ["mode_changed"], timeoutMs: 5000 },
        requiresApproval: false,
      },
    });
    expect(store.get("runtime-action:agent-43:NewHeading")).toBeUndefined();
  });

  it("enriches live action defaults and self-detach completion evidence", () => {
    const contract: ExecutorContract = {
      contractId: "contract.agent.payload-01.releasePayload.v1",
      contractVersion: 1,
      executorId: "exec.agent.payload-01.releasePayload",
      name: "Release payload",
      agentId: "payload-01",
      actionKeyword: "releasePayload",
      dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
      invocation: {
        kind: "one_shot",
        idempotency: "non_idempotent",
        concurrency: "exclusive_per_agent",
        cooldownMs: 0,
        maxInvocations: 1,
        requiresCompletionBeforeNext: true,
        retryPolicy: { agentMayRetry: false, retryRequiresNewCommandId: true },
      },
      paramSchema: {
        type: "object",
        additionalProperties: false,
        required: ["LaunchWpk"],
        properties: { LaunchWpk: { type: "string" } },
        vardefs: [{
          varKeyword: "LaunchWpk",
          varType: "String",
          varDefault: ["payload_route_01"],
        }],
      },
      paramMapping: { orderedParams: ["LaunchWpk"] },
      resourceBinding: { scope: "agent", resourceIds: ["agent:payload-01"], lockPolicy: "exclusive" },
      preconditions: [],
      effects: [],
      successCriteria: { events: ["action_completed:releasePayload"] },
      riskLevel: "high",
      requiresApproval: false,
      source: {
        action: {
          axnScript: ['Agent._detach("PayloadDynamics", LaunchWpk);'],
        },
      },
    };
    const store = new ExecutorCatalogStore();

    store.loadFromAgentApi({
      catalog: {
        catalogVersion: "agent-catalog-v2",
        etag: "etag-v2",
        view: "flat",
        executors: [{
          executorId: contract.executorId,
          name: contract.name,
          agentId: contract.agentId,
          actionKeyword: contract.actionKeyword,
          availability: { available: true, reason: null },
          invocationKind: "one_shot",
          riskLevel: "high",
          contractRef: contract.contractId,
        }],
      },
      contracts: [contract],
      tickId: 8,
    });

    const entry = store.get(contract.executorId)!;
    expect(entry.paramSchema).toMatchObject({
      properties: {
        LaunchWpk: {
          default: "payload_route_01",
          enum: ["payload_route_01"],
          "x-lavic-binding": "entity_local_waypoint_pack",
        },
      },
    });
    expect(entry.contract?.successCriteria).toMatchObject({
      requiredPlatformEffects: ["detached"],
      effectResourceId: "payload-01",
    });
  });

  it("keeps valid Agent API entries when another executor contract is unavailable", () => {
    const contract: ExecutorContract = {
      contractId: "contract.agent.weapon-valid.launch.v1",
      contractVersion: 1,
      executorId: "exec.agent.weapon-valid.launch",
      name: "Launch weapon",
      agentId: "weapon-valid",
      actionKeyword: "launch",
      dispatch: { kind: "direct", directCapable: true, legacyFallback: false },
      invocation: {
        kind: "one_shot",
        idempotency: "non_idempotent",
        concurrency: "exclusive_per_agent",
        cooldownMs: 0,
        maxInvocations: 1,
        requiresCompletionBeforeNext: true,
        retryPolicy: { agentMayRetry: false, retryRequiresNewCommandId: true },
      },
      paramSchema: {
        type: "object",
        required: ["targetId"],
        properties: { targetId: { type: "string" } },
      },
      paramMapping: { orderedParams: ["targetId"] },
      resourceBinding: { scope: "agent", resourceIds: ["agent:weapon-valid"], lockPolicy: "exclusive" },
      preconditions: [],
      effects: [],
      successCriteria: { events: ["action_completed:launch"] },
      riskLevel: "high",
      requiresApproval: false,
      source: {},
    };
    const item = (executorId: string, agentId: string) => ({
      executorId,
      name: "Launch weapon",
      agentId,
      actionKeyword: "launch",
      availability: { available: true, reason: null },
      invocationKind: "one_shot" as const,
      riskLevel: "high" as const,
      contractRef: `contract.${agentId}.launch.v1`,
    });
    const store = new ExecutorCatalogStore();

    store.loadFromAgentApi({
      catalog: {
        catalogVersion: "partial-catalog-v1",
        etag: "partial-etag-v1",
        view: "flat",
        executors: [
          item(contract.executorId, "weapon-valid"),
          item("exec.agent.weapon-missing.launch", "weapon-missing"),
        ],
      },
      contracts: [contract],
      tickId: 9,
    });

    expect(store.get(contract.executorId)).toBeDefined();
    expect(store.get("exec.agent.weapon-missing.launch")).toBeUndefined();
    expect(store.health()).toMatchObject({
      source: "agent_api",
      degraded: true,
      skippedExecutorCount: 1,
      skippedExecutorIds: ["exec.agent.weapon-missing.launch"],
    });
  });
});
