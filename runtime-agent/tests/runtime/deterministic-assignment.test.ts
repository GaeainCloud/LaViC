import { describe, expect, it } from "vitest";

import {
  buildDeterministicAssignment,
  canonicalizeDeterministicAssignmentPatches,
  loadTaskGoalAutomationConfig,
} from "../../src/runtime/deterministic-assignment.js";
import type { LoadedScenario } from "../../src/schemas/runtime.js";
import {
  createExecutorCatalogEntry,
  createTaskGoal,
  createTaskGoalPatch,
} from "../helpers/taskgoal-fakes.js";

function automationConfig() {
  const scenario = {
    plans: [{
      data: {
        domainRuntime: {
          taskGoal: {
            assignmentPolicies: [{
              id: "observed-zone-resource-assignment",
              match: { agentIds: ["resource-coordinator"] },
              target: {
                collection: "targets",
                idFields: ["zoneId", "id"],
                referenceFields: ["zoneId", "entityId", "id"],
                locationFields: ["location"],
                matchFields: ["targetType"],
                includesAny: ["incident-zone"],
                observerFields: ["observedBy"],
                removalEventTypes: ["zone_removed"],
              },
              prerequisite: {
                goalIdPrefixes: ["inspect-zone-"],
                ownerAgentIds: ["scene-observer"],
                observerRequired: true,
                evidence: {
                  eventTypes: ["zone_updated"],
                  targetFields: ["zoneId"],
                  sourceFields: ["sourceAgentId"],
                  sourceBinding: "observer",
                  minCount: 2,
                  distinctTicks: true,
                  afterGoalCreated: true,
                },
              },
              resources: {
                primary: {
                  collection: "platforms",
                  idFields: ["agentId", "id"],
                  locationFields: ["position"],
                  includesAny: ["rescue-vehicle"],
                  executorAction: "routeVehicle",
                  usageParamKeys: ["vehicleId"],
                },
                secondary: {
                  collection: "platforms",
                  idFields: ["agentId", "id"],
                  locationFields: ["position"],
                  includesAny: ["aid-package"],
                  executorAction: "deliverPackage",
                  usageParamKeys: ["packageId"],
                },
                pairing: {
                  secondaryLinkFields: ["carrierId"],
                  maxDistanceMeters: 50,
                },
              },
              concurrency: {
                blockingGoalIdPrefixes: ["position-resource-", "deliver-resource-"],
                blockingActions: ["routeVehicle", "deliverPackage"],
                reusableResourceStates: ["cancelled"],
              },
              taskGoal: {
                idTemplate: "position-resource-{primaryId}-for-{targetId}",
                acceptPatchIdPrefixes: ["position-resource-"],
                objectiveTemplate: "Position {primaryId} near {targetId}",
                reasonTemplate: "Policy {policyId} selected {primaryId} and {secondaryId}",
                ownerAgentId: "resource-coordinator",
                group: "response",
                authorityLevel: "coordinator",
                executorFrom: "primary",
                priority: 90,
                executorParams: {
                  action: "$primary.action",
                  targetId: "$target.id",
                  vehicleId: "$primary.id",
                  packageId: "$secondary.id",
                  targetLocation: "$target.location",
                  heading: "$compute.bearingPrimaryToTarget",
                  speed: 20,
                },
                preconditions: {
                  observationGoalId: "$prerequisite.taskGoalId",
                  observedBy: "$observer.id",
                },
                successCriteria: { targetId: "$target.id" },
              },
            }],
            cleanupRules: [{
              id: "remove-old-stage",
              ownerAgentIds: ["old-planner"],
              taskGoalIdPrefixes: ["old-plan-"],
              reason: "obsolete planning stage removed",
            }],
          },
        },
      },
    }],
  } as unknown as LoadedScenario;
  return loadTaskGoalAutomationConfig(scenario);
}

const trigger = {
  type: "world_event" as const,
  id: "trigger-zone-001",
  globalGoalId: "response-v1",
  entityIds: ["zone-001"],
};

const worldStateSummary = {
  targets: [{
    id: "zone-001",
    zoneId: "zone-001",
    targetType: "incident-zone",
    observedBy: "sensor-001",
    location: { lon: 119.992, lat: 30.789, hgt: 20 },
  }],
  platforms: [
    {
      id: "vehicle-001",
      agentId: "vehicle-001",
      label: "rescue-vehicle",
      status: "active",
      position: { lon: 119.938, lat: 30.741, hgt: 20 },
    },
    {
      id: "package-001",
      agentId: "package-001",
      label: "aid-package",
      carrierId: "vehicle-001",
      status: "active",
      position: { lon: 119.938, lat: 30.741, hgt: 20 },
    },
    {
      id: "vehicle-002",
      agentId: "vehicle-002",
      label: "rescue-vehicle",
      status: "active",
      position: { lon: 119.91, lat: 30.71, hgt: 20 },
    },
    {
      id: "package-002",
      agentId: "package-002",
      label: "aid-package",
      carrierId: "vehicle-002",
      status: "active",
      position: { lon: 119.91, lat: 30.71, hgt: 20 },
    },
  ],
};

const recentEvents = [{
  type: "zone_updated",
  count: 2,
  firstTickId: 2,
  lastTickId: 5,
  zoneId: "zone-001",
  sourceAgentId: "sensor-001",
  latestLocation: { lon: 119.992, lat: 30.789, hgt: 20 },
}];

const observationGoal = createTaskGoal({
  taskGoalId: "inspect-zone-sensor-001-zone-001",
  parentGlobalGoalId: "response-v1",
  ownerAgentId: "scene-observer",
  state: "succeeded",
  createdAtTick: 1,
  executorParams: { targetId: "zone-001", observedBy: "sensor-001" },
});

const executors = ["001", "002"].flatMap((suffix) => [
  createExecutorCatalogEntry({
    executorId: `exec.agent.vehicle-${suffix}.routeVehicle`,
    engineAction: "routeVehicle",
    instanceSelector: { instanceId: `vehicle-${suffix}` },
  }),
  createExecutorCatalogEntry({
    executorId: `exec.agent.package-${suffix}.deliverPackage`,
    engineAction: "deliverPackage",
    instanceSelector: { instanceId: `package-${suffix}` },
  }),
]);

function build(overrides: Partial<Parameters<typeof buildDeterministicAssignment>[0]> = {}) {
  return buildDeterministicAssignment({
    policies: automationConfig().assignmentPolicies,
    agentId: "resource-coordinator",
    agentRunId: "run-resource-coordinator-5",
    trigger,
    worldStateSummary,
    recentEvents,
    taskGoals: [observationGoal],
    executors,
    ...overrides,
  });
}

describe("declarative deterministic assignment", () => {
  it("loads assignment and cleanup rules from scenario domain config", () => {
    expect(automationConfig()).toMatchObject({
      assignmentPolicies: [{ id: "observed-zone-resource-assignment" }],
      cleanupRules: [{ id: "remove-old-stage", reason: "obsolete planning stage removed" }],
    });
  });

  it("builds a complete assignment without domain-specific runtime code", () => {
    const decision = build();
    expect(decision).toMatchObject({
      status: "eligible",
      policyId: "observed-zone-resource-assignment",
      targetId: "zone-001",
      resourceIds: { primary: "vehicle-001", secondary: "package-001" },
    });
    if (decision.status !== "eligible" || decision.taskGoalPatch.op !== "create") return;
    expect(decision.taskGoalPatch).toMatchObject({
      taskGoalId: "position-resource-vehicle-001-for-zone-001",
      executorId: "exec.agent.vehicle-001.routeVehicle",
      executorParams: {
        action: "routeVehicle",
        targetId: "zone-001",
        vehicleId: "vehicle-001",
        packageId: "package-001",
        speed: 20,
      },
    });
    expect(decision.taskGoalPatch.executorParams.heading).toEqual(expect.any(Number));
  });

  it("ignores a near-zero world target and binds the latest valid event location", () => {
    const decision = build({
      worldStateSummary: {
        ...worldStateSummary,
        targets: [{
          ...worldStateSummary.targets[0],
          location: { lon: 0.0000321, lat: 0, hgt: 0 },
        }],
      },
      recentEvents: [
        {
          ...recentEvents[0],
          latestLocation: { lon: 119.991, lat: 30.788, hgt: 20 },
          lastTickId: 4,
        },
        {
          ...recentEvents[0],
          latestLocation: { lon: 119.992, lat: 30.789, hgt: 20 },
          lastTickId: 5,
        },
      ],
    });

    expect(decision.status).toBe("eligible");
    if (decision.status !== "eligible" || decision.taskGoalPatch.op !== "create") return;
    expect(decision.taskGoalPatch.executorParams).toMatchObject({
      targetLocation: { lon: 119.992, lat: 30.789, hgt: 20 },
    });
  });

  it("normalizes scenario-specific resource status aliases", () => {
    const config = automationConfig();
    for (const selector of [
      config.assignmentPolicies[0].resources.primary,
      config.assignmentPolicies[0].resources.secondary!,
    ]) {
      selector.availableValues = ["available"];
      selector.statusAliases = { operational: "available" };
    }
    const operationalWorld = {
      ...worldStateSummary,
      platforms: worldStateSummary.platforms.map((platform) => ({
        ...platform,
        status: " Operational ",
      })),
    };

    expect(build({
      policies: config.assignmentPolicies,
      worldStateSummary: operationalWorld,
    })).toMatchObject({
      status: "eligible",
      resourceDiagnostics: {
        primary: {
          selectorMatched: 2,
          statusRejected: 0,
          eligible: 2,
          observedStatuses: { available: 2 },
        },
        secondary: {
          selectorMatched: 2,
          statusRejected: 0,
          eligible: 2,
          observedStatuses: { available: 2 },
        },
      },
    });
  });

  it("reports status filtering separately from selector and executor filtering", () => {
    const runningWorld = {
      ...worldStateSummary,
      platforms: worldStateSummary.platforms.map((platform) => ({
        ...platform,
        status: "running",
      })),
    };

    expect(build({ worldStateSummary: runningWorld })).toMatchObject({
      status: "unavailable",
      reason: "no primary resource has a configured available status",
      resourceDiagnostics: {
        primary: {
          totalEntities: 4,
          selectorMatched: 2,
          statusRejected: 2,
          executorMissing: 0,
          eligible: 0,
          observedStatuses: { running: 2 },
          availableValues: ["active", "available", "ready"],
        },
      },
    });
  });

  it("reports missing executors after resources pass selector and status checks", () => {
    expect(build({
      executors: executors.filter((executor) => executor.engineAction !== "routeVehicle"),
    })).toMatchObject({
      status: "unavailable",
      reason: "no primary resource exposes the configured available executor",
      resourceDiagnostics: {
        primary: {
          selectorMatched: 2,
          statusRejected: 0,
          executorMissing: 2,
          eligible: 0,
        },
      },
    });
  });

  it("uses an LLM patch only as acceptance and replaces its resource fields", () => {
    const raw = createTaskGoalPatch("create", {
      taskGoalId: "position-resource-invented-for-zone-001",
      executorId: "invented-executor",
      executorParams: { vehicleId: "invented" },
    });
    const result = canonicalizeDeterministicAssignmentPatches(build(), [raw]);
    expect(result.outcome).toBe("canonicalized");
    expect(result.patches[0]).toMatchObject({
      taskGoalId: "position-resource-vehicle-001-for-zone-001",
      executorId: "exec.agent.vehicle-001.routeVehicle",
    });
  });

  it("does not allocate before the configured prerequisite exists", () => {
    expect(build({ taskGoals: [] })).toMatchObject({
      status: "unavailable",
      reason: "configured prerequisite intent is not established",
    });
  });

  it("does not count evidence before the prerequisite", () => {
    expect(build({ recentEvents: [{ ...recentEvents[0], firstTickId: 0, lastTickId: 1 }] })).toMatchObject({
      status: "unavailable",
      reason: "configured post-prerequisite evidence threshold is not met",
    });
  });

  it("does not treat multiple echoes aggregated in one tick as sustained observation", () => {
    expect(build({
      recentEvents: [{ ...recentEvents[0], count: 2, firstTickId: 5, lastTickId: 5 }],
    })).toMatchObject({
      status: "unavailable",
      reason: "configured post-prerequisite evidence threshold is not met",
    });
  });

  it("keeps one active assignment per target", () => {
    const active = createTaskGoal({
      taskGoalId: "position-resource-vehicle-002-for-zone-001",
      ownerAgentId: "resource-coordinator",
      state: "executing",
      executorParams: { action: "routeVehicle", vehicleId: "vehicle-002", packageId: "package-002", targetId: "zone-001" },
    });
    expect(build({ taskGoals: [observationGoal, active] })).toMatchObject({
      status: "unavailable",
      reason: "a configured assignment goal is already active for this target",
    });
  });

  it("moves to the next unused resource pair after a failed assignment", () => {
    const failed = createTaskGoal({
      taskGoalId: "position-resource-vehicle-001-for-zone-001",
      ownerAgentId: "resource-coordinator",
      state: "failed",
      executorParams: { action: "routeVehicle", vehicleId: "vehicle-001", packageId: "package-001", targetId: "zone-001" },
    });
    expect(build({ taskGoals: [observationGoal, failed] })).toMatchObject({
      status: "eligible",
      resourceIds: { primary: "vehicle-002", secondary: "package-002" },
    });
  });

  it("leaves agents without a policy on the normal LLM path", () => {
    expect(build({ agentId: "unconfigured-agent" })).toMatchObject({
      status: "not_applicable",
    });
  });
});

function primaryEvidenceAutomationConfig() {
  const scenario = {
    plans: [{
      data: {
        domainRuntime: {
          taskGoal: {
            assignmentPolicies: [{
              id: "assigned-vehicle-evidence-release",
              match: { agentIds: ["incident-commander"] },
              target: {
                collection: "targets",
                idFields: ["zoneId", "id"],
                referenceFields: ["zoneId", "entityId", "id"],
                locationFields: ["location"],
                matchFields: ["targetType"],
                includesAny: ["incident-zone"],
                observerFields: [],
              },
              prerequisite: {
                goalIdPrefixes: ["position-resource-"],
                ownerAgentIds: ["resource-coordinator"],
                observerRequired: true,
                evidence: {
                  eventTypes: ["zone_detected", "zone_updated"],
                  targetFields: ["zoneId"],
                  sourceFields: ["sourceAgentId"],
                  sourceBinding: "primary",
                  minCount: 1,
                  distinctTicks: false,
                  afterGoalCreated: true,
                },
              },
              resources: {
                primary: {
                  collection: "platforms",
                  idFields: ["agentId", "id"],
                  locationFields: ["position"],
                  includesAny: ["rescue-vehicle"],
                  executorAction: "routeVehicle",
                  usageParamKeys: ["releaseVehicleId"],
                },
                secondary: {
                  collection: "platforms",
                  idFields: ["agentId", "id"],
                  locationFields: ["position"],
                  includesAny: ["aid-package"],
                  executorAction: "deliverPackage",
                  usageParamKeys: ["releasePackageId"],
                },
                pairing: {
                  secondaryLinkFields: ["carrierId"],
                  maxDistanceMeters: 50,
                },
              },
              concurrency: {
                blockingGoalIdPrefixes: ["release-package-"],
                blockingActions: ["deliverPackage"],
                reusableResourceStates: ["cancelled"],
              },
              taskGoal: {
                idTemplate: "release-package-{secondaryId}-for-{targetId}",
                acceptPatchIdPrefixes: ["release-package-"],
                objectiveTemplate: "Release {secondaryId} from {primaryId} for {targetId}",
                reasonTemplate: "Policy {policyId} received evidence from {primaryId}",
                ownerAgentId: "incident-commander",
                executorFrom: "secondary",
                executorParams: {
                  action: "$secondary.action",
                  targetId: "$target.id",
                  vehicleId: "$primary.id",
                  releaseVehicleId: "$primary.id",
                  packageId: "$secondary.id",
                  releasePackageId: "$secondary.id",
                },
                preconditions: {
                  approachGoalId: "$prerequisite.taskGoalId",
                  perceivedBy: "$primary.id",
                },
                successCriteria: {},
              },
            }],
          },
        },
      },
    }],
  } as unknown as LoadedScenario;
  return loadTaskGoalAutomationConfig(scenario);
}

describe("primary-resource evidence binding", () => {
  const approachGoal = createTaskGoal({
    taskGoalId: "position-resource-vehicle-002-for-zone-001",
    ownerAgentId: "resource-coordinator",
    state: "executing",
    createdAtTick: 2,
    executorParams: {
      action: "routeVehicle",
      targetId: "zone-001",
      vehicleId: "vehicle-002",
      packageId: "package-002",
    },
  });

  function buildRelease(sourceAgentId?: string) {
    return buildDeterministicAssignment({
      policies: primaryEvidenceAutomationConfig().assignmentPolicies,
      agentId: "incident-commander",
      agentRunId: "run-incident-commander-6",
      trigger: { ...trigger, id: "trigger-release-zone-001" },
      worldStateSummary,
      recentEvents: sourceAgentId
        ? [{
            type: "zone_updated",
            tickId: 6,
            zoneId: "zone-001",
            sourceAgentId,
          }]
        : [],
      taskGoals: [approachGoal],
      executors,
    });
  }

  it("selects only the assigned primary resource that produced the target evidence", () => {
    expect(buildRelease("vehicle-002")).toMatchObject({
      status: "eligible",
      policyId: "assigned-vehicle-evidence-release",
      resourceIds: { primary: "vehicle-002", secondary: "package-002" },
      taskGoalPatch: {
        taskGoalId: "release-package-package-002-for-zone-001",
        executorId: "exec.agent.package-002.deliverPackage",
        dependsOn: ["position-resource-vehicle-002-for-zone-001"],
        preconditions: {
          perceivedBy: "vehicle-002",
        },
      },
    });
  });

  it("does not treat the approach goal alone as release evidence", () => {
    expect(buildRelease()).toMatchObject({
      status: "unavailable",
      reason: "configured post-prerequisite evidence does not originate from an eligible primary resource",
    });
  });

  it.each(["vehicle-001", "package-002", "sensor-001"])(
    "rejects release evidence emitted by non-assigned source %s",
    (sourceAgentId) => {
      expect(buildRelease(sourceAgentId)).toMatchObject({
        status: "unavailable",
        reason: "configured post-prerequisite evidence does not originate from an eligible primary resource",
      });
    },
  );
});
