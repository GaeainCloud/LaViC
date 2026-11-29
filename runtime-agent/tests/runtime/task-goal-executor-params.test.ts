import { describe, expect, it } from "vitest";

import {
  normalizeTargetBoundWeaponExecutor,
  normalizeTaskGoalExecutorParams,
  normalizeTaskGoalPatchExecutorParams,
} from "../../src/runtime/task-goal-executor-params.js";
import { geographicDistanceMeters } from "../../src/runtime/geospatial.js";
import { createExecutorCatalogEntry, createTaskGoalPatch } from "../helpers/taskgoal-fakes.js";

describe("task goal executor params normalization", () => {
  it("redirects a target-bound internal detonation action to the same weapon's launch action", () => {
    const detonate = createExecutorCatalogEntry({
      executorId: "exec.agent.weapon-1.gHW3ih5F",
      engineAction: "gHW3ih5F",
      agentId: "weapon-1",
      agentInstanceId: "weapon-1",
      instanceSelector: { instanceId: "weapon-1" },
      paramSchema: { type: "object", properties: {}, additionalProperties: false },
    });
    const launch = createExecutorCatalogEntry({
      executorId: "exec.agent.weapon-1.wTWpSCUl",
      engineAction: "wTWpSCUl",
      agentId: "weapon-1",
      agentInstanceId: "weapon-1",
      instanceSelector: { instanceId: "weapon-1" },
      paramSchema: {
        type: "object",
        properties: {
          Location: { type: "array", lavicType: "Location" },
          LaunchWpk: { type: "string", enum: ["route0"], default: "route0" },
        },
        required: ["Location", "LaunchWpk"],
        additionalProperties: false,
      },
    });
    const patch = createTaskGoalPatch("create", {
      kind: "action",
      executorId: detonate.executorId,
      executorParams: {},
      preconditions: { targetId: "target-802" },
      successCriteria: { targetId: "target-802" },
    });

    const normalized = normalizeTargetBoundWeaponExecutor(patch, [detonate, launch]);

    expect(normalized).toMatchObject({
      op: "create",
      executorId: launch.executorId,
      executorParams: { targetId: "target-802", LaunchWpk: "route0" },
    });
  });

  it("recovers a strike targetId from success criteria before executor validation", () => {
    const catalogExecutor = createExecutorCatalogEntry({
      executorId: "exec.agent.yj91-01.wTWpSCUl",
      engineAction: "wTWpSCUl",
      paramSchema: {
        type: "object",
        properties: {
          targetId: { type: "string" },
          Location: { type: "array", lavicType: "Location" },
        },
        required: ["targetId", "Location"],
      },
    });
    const patch = normalizeTaskGoalPatchExecutorParams({
      op: "create",
      taskGoalId: "retry-2",
      parentGlobalGoalId: "mission",
      ownerAgentId: "operator",
      authorityLevel: "frontline",
      objective: "重试打击 M167",
      kind: "action",
      executorId: catalogExecutor.executorId,
      executorParams: { Location: ["120", "25", "0", "0", "10"] },
      preconditions: { confirmedTrackId: "track-778" },
      successCriteria: { targetId: "778", targetRole: "short_range_air_defense" },
      dependsOn: [],
      priority: 50,
      trigger: { type: "immediate" },
      sourceAgentRunId: "run-2",
      reason: "replacement attempt",
    }, { catalogExecutor });

    expect(patch.op).toBe("create");
    if (patch.op === "create") expect(patch.executorParams).toEqual({ targetId: "778" });
  });
  it("canonicalizes waypoint action params without leaking waypoint aliases", () => {
    const waypoint = { lon: 119.875, lat: 30.6928, hgt: 200 };

    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      targetLocation: waypoint,
      waypoints: [waypoint],
      waypoint,
      lon: waypoint.lon,
      lat: waypoint.lat,
      hgt: waypoint.hgt,
      observationRadiusMeters: 500,
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
    });

    expect(params).toEqual({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      targetId: "fire-source-002",
      params: [waypoint],
      observationRadiusMeters: 500,
    });
  });

  it("uses a five-dimensional Location value when the runtime action schema declares params as Location", () => {
    const waypoint = { lon: 119.875, lat: 30.6928, hgt: 200 };

    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      waypoints: [waypoint],
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "runtime-action:uav-1:agent-action_NewHeading",
        engineAction: "NewHeading",
        paramSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      }),
    });

    expect(params).toEqual({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      targetId: "fire-source-002",
      params: ["119.875", "30.6928", "200", "0", "0"],
    });
  });

  it("projects an observation waypoint into the scenario-declared radius", () => {
    const fireLocation = { lon: 119.992, lat: 30.789, hgt: 0 };
    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      targetId: "incident-001",
      observationCenter: fireLocation,
      minimumObservationDistanceMeters: 150,
      preferredObservationDistanceMeters: 200,
      observationRadiusMeters: 250,
      waypoint: { lon: 119.989299, lat: 30.776578, hgt: 200 },
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "runtime-action:uav-1:agent-action_NewHeading",
        engineAction: "NewHeading",
        paramSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      }),
    });

    const location = params.params as string[];
    expect(geographicDistanceMeters(fireLocation, {
      lon: Number(location[0]),
      lat: Number(location[1]),
    })).toBeCloseTo(200, 3);
    expect(params).toMatchObject({
      preferredObservationDistanceMeters: 200,
      observationRadiusMeters: 250,
    });
  });

  it("moves an observation waypoint away from the exact reference center", () => {
    const fireLocation = { lon: 119.992, lat: 30.789, hgt: 0 };
    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      targetId: "incident-001",
      fireLocation,
      minimumObservationDistanceMeters: 150,
      preferredObservationDistanceMeters: 200,
      observationRadiusMeters: 250,
      waypoint: { ...fireLocation, hgt: 200 },
    });

    const location = (params.params as Array<Record<string, number>>)[0];
    expect(geographicDistanceMeters(fireLocation, {
      lon: location.lon,
      lat: location.lat,
    })).toBeCloseTo(200, 6);
  });

  it("ignores a near-zero Location alias and uses the next valid waypoint", () => {
    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      targetId: "incident-001",
      params: ["0.0000321", "0", "0", "0", "0"],
      waypoint: { lon: 119.992, lat: 30.789, hgt: 200 },
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "runtime-action:uav-1:agent-action_NewHeading",
        engineAction: "NewHeading",
        paramSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      }),
    });

    expect(params.params).toEqual(["119.992", "30.789", "200", "0", "0"]);
  });

  it("recognizes Location metadata from an Agent API JSON Schema property", () => {
    const waypoint = { lon: 119.875, lat: 30.6928, hgt: 200 };

    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      waypoints: [waypoint],
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "runtime-action:uav-1:agent-action_NewHeading",
        engineAction: "NewHeading",
        paramSchema: {
          type: "object",
          properties: {
            params: { type: "array", lavicType: "Location" },
          },
        },
      }),
    });

    expect(params.params).toEqual(["119.875", "30.6928", "200", "0", "0"]);
  });

  it("preserves five-dimensional Location params through task goal normalization", () => {
    const params = normalizeTaskGoalExecutorParams({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      params: ["119.901", "30.701", "250", "0", "12.5"],
    }, {
      executorId: "runtime-action:uav-1:agent-action_NewHeading",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "runtime-action:uav-1:agent-action_NewHeading",
        engineAction: "NewHeading",
        paramSchema: {
          vardefs: [{ varKeyword: "params", varType: "Location" }],
        },
      }),
    });

    expect(params).toEqual({
      action: "NewHeading",
      fireSourceId: "fire-source-002",
      observedBy: "uav-1",
      targetId: "fire-source-002",
      params: ["119.901", "30.701", "250", "0", "12.5"],
    });
  });

  it("binds generic location fields and canonical entity-local references from the executor contract", () => {
    const params = normalizeTaskGoalExecutorParams({
      action: "releasePayload",
      targetId: "target-002",
      Location: { lon: 119.875, lat: 30.6928, hgt: 200 },
      LaunchWpk: "invented-route",
    }, {
      executorId: "exec.agent.payload-01.releasePayload",
      catalogExecutor: createExecutorCatalogEntry({
        executorId: "exec.agent.payload-01.releasePayload",
        engineAction: "releasePayload",
        paramSchema: {
          type: "object",
          additionalProperties: false,
          required: [
            "TargetLoc_lon",
            "TargetLoc_lat",
            "TargetLoc_hgt",
            "TargetLoc_ref",
            "TargetLoc_simtime",
            "TargetFireSourceId",
            "LaunchWpk",
          ],
          properties: {
            TargetLoc_lon: { type: "number" },
            TargetLoc_lat: { type: "number" },
            TargetLoc_hgt: { type: "number" },
            TargetLoc_ref: { type: "number", default: 1 },
            TargetLoc_simtime: { type: "number", default: 0 },
            TargetFireSourceId: { type: "string" },
            LaunchWpk: { type: "string", enum: ["payload_route_01"] },
          },
        },
      }),
    });

    expect(params).toMatchObject({
      TargetLoc_lon: 119.875,
      TargetLoc_lat: 30.6928,
      TargetLoc_hgt: 200,
      TargetLoc_ref: 1,
      TargetLoc_simtime: 0,
      TargetFireSourceId: "target-002",
      LaunchWpk: "payload_route_01",
    });
  });
});
