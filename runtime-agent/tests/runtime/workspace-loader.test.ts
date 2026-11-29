import path from "node:path";

import { describe, expect, it } from "vitest";

import { loadScenarioWorkspace } from "../../src/workspace/loader.js";
import { loadTaskGoalAutomationConfig } from "../../src/runtime/deterministic-assignment.js";
import { loadAgentContracts } from "../../src/agents/agent-md-loader.js";

const workspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace",
);
const forestWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-forest-fire",
);
const strikeWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-air-strike",
);
const multiTargetTotWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-multi-target-tot",
);
const contestedAirSeadWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-contested-air-sead",
);
const maritimeEscortAswWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-maritime-escort-asw",
);
const jointIslandOperationWorkspacePath = path.join(
  process.cwd(),
  "examples",
  "workspace-joint-island-operation",
);

describe("loadScenarioWorkspace", () => {
  it.each([
    ["S01", contestedAirSeadWorkspacePath],
    ["S02", multiTargetTotWorkspacePath],
    ["S03", maritimeEscortAswWorkspacePath],
    ["S04", jointIslandOperationWorkspacePath],
  ])("keeps %s runtime references aligned with its workspace files", async (name, workspace) => {
    const scenario = await loadScenarioWorkspace({
      recordSig: `sr_${name.toLowerCase()}_workspace_contract_test`,
      workspacePath: workspace,
    });

    expect([...scenario.runtime.agents].sort()).toEqual(
      scenario.agents.map((agent) => agent.agentId).sort(),
    );
    expect(scenario.runtime.taskGoal).toMatchObject({
      decisionLoop: "task_goal",
      todoSourceMode: "task_goal_executor",
      globalPlanningEnabled: true,
      autoCompleteGlobalGoalOnChildSuccess: false,
    });
    expect(scenario.workflows.map((workflow) => workflow.name)).toEqual(["default"]);
    expect(scenario.plans).toHaveLength(1);
    expect(scenario.rules).toMatchObject({
      agents: expect.stringMatching(/Runtime Rules/),
      soul: expect.stringMatching(/Mission Character/),
      tools: expect.stringMatching(/Tools/),
      scenario: expect.stringMatching(/S0[1-4]/),
      memory: expect.stringMatching(/Persistent Scenario Memory/),
      user: expect.stringMatching(/User Intent/),
    });

    const { contracts, errors } = await loadAgentContracts(workspace);
    expect(errors).toEqual([]);
    expect(contracts).toHaveLength(scenario.agents.length);
    expect(
      contracts.some(
        (contract) =>
          ["coordinator", "supervisor"].includes(contract.authorityLevel) &&
          contract.outputPolicy.includes("task_goal.create"),
      ),
    ).toBe(true);
  });

  it("loads the example workspace and validates agent/workflow references", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_231402972089597952",
      workspacePath,
    });

    expect(scenario.agents).toHaveLength(4);
    expect(scenario.workflows).toHaveLength(1);
    expect(
      scenario.agents.find((agent) => agent.agentId === "blue-strike-coordinator")
        ?.allowedCommands,
    ).toContain("environment.query.overview");
  });

  it("loads the forest fire workspace", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_forest_test",
      workspacePath: forestWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(4);
    expect(scenario.agents.map((agent) => agent.agentId)).not.toContain(
      "fire-suppression-planner",
    );
    expect(scenario.workflows.map((workflow) => workflow.name)).toEqual(["default"]);
    expect(
      scenario.agents.find(
        (agent) => agent.agentId === "forest-fire-incident-commander",
      )?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(
      scenario.agents.find(
        (agent) => agent.agentId === "uav-fire-scene-observer",
      )?.inputs,
    ).toEqual(expect.arrayContaining([
      "world.targets",
      "world.events",
      "task_goal.all",
      "executor_catalog.*",
    ]));
    expect(scenario.rules.user).toContain("森林防火");
    expect(scenario.rules.scenario).toContain("forest-airport-001");
    expect(scenario.rules.agents).toContain("fire-source-001");
    expect(scenario.rules.scenario).toContain("fire-source-002");
    expect(scenario.rules.memory).toContain("dispatch_order");
    expect(scenario.plans ?? []).toHaveLength(1);
    expect(scenario.plans?.[0]?.data).toMatchObject({
      planId: "forest-fire-suppression-v1",
      domainRuntime: {
        profile: "forest-fire",
      },
      dispatchPolicy: {
        action: "releaseFireSuppressionBomb",
        payloadType: "fire_suppression_bomb",
      },
    });
    const automation = loadTaskGoalAutomationConfig(scenario);
    expect(automation.assignmentPolicies).toHaveLength(2);
    expect(automation.assignmentPolicies[0]).toMatchObject({
        id: "sustained-observation-air-resource-assignment",
        match: { agentIds: ["air-resource-coordinator"] },
        prerequisite: {
          evidence: {
            sourceBinding: "observer",
            minCount: 2,
            distinctTicks: true,
          },
        },
        resources: {
          primary: {
            availableValues: ["available"],
            statusAliases: { running: "available" },
          },
          secondary: {
            availableValues: ["available"],
            statusAliases: { running: "available" },
          },
        },
    });
    expect(automation.assignmentPolicies[1]).toMatchObject({
      id: "airtanker-perception-payload-release",
      match: { agentIds: ["forest-fire-incident-commander"] },
      prerequisite: {
        goalIdPrefixes: ["position-aircraft-"],
        evidence: {
          sourceBinding: "primary",
          minCount: 1,
          afterGoalCreated: true,
        },
      },
      taskGoal: {
        executorFrom: "secondary",
        dependsOnPrerequisite: true,
      },
    });
    expect(automation.cleanupRules).toMatchObject([
      { id: "remove-obsolete-suppression-planning-stage" },
    ]);
    expect(
      scenario.agents.find((agent) => agent.agentId === "uav-fire-scene-observer")
        ?.prompt,
    ).toContain("successCriteria.temporalEvidence");
    expect(
      scenario.agents.find((agent) => agent.agentId === "uav-fire-scene-observer")
        ?.prompt,
    ).toContain("输出空 `patches`");
    expect(
      scenario.agents.find((agent) => agent.agentId === "uav-fire-scene-observer")
        ?.prompt,
    ).toContain("输出 UAV 指点飞行 TaskGoal");
    expect(
      scenario.agents.find((agent) => agent.agentId === "forest-fire-incident-commander")
        ?.prompt,
    ).toContain("UAV 回波、其他灭火飞机回波和载荷回波都不能代替");
  });

  it("loads the air strike workspace with adaptive cadence and strike agents", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_air_strike_test",
      workspacePath: strikeWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(3);
    expect(
      scenario.agents.find((agent) => agent.agentId === "red-strike-commander")
        ?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(scenario.runtime.adaptiveTick).toMatchObject({
      enabled: true,
      idleTickHz: 0.25,
      activeTickHz: 1,
    });
    expect(scenario.rules.user).toContain("红方战机指令速度 `300`");
    expect(scenario.rules.memory).toContain("one_target_one_handle_agent");
  });

  it("loads the multi-target TOT workspace and its four-role review chain", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_multi_target_tot_test",
      workspacePath: multiTargetTotWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(4);
    expect(scenario.workflows.map((workflow) => workflow.name)).toEqual(["default"]);
    expect(scenario.plans?.[0]?.data).toMatchObject({
      planId: "multi-target-tot-s02-v1",
      mode: "hybrid",
      resourcePolicy: {
        uniqueWeaponAssignment: true,
        requireBdaAfterImpact: true,
      },
    });
    expect(
      scenario.agents.find(
        (agent) => agent.agentId === "strike-package-commander",
      )?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(scenario.rules.scenario).toContain("red-runway-b1/b2");
    expect(scenario.rules.agents).toContain("objective_contribution=0");
    expect(scenario.rules.memory).toContain("39 个 Instagent");
  });

  it("loads the contested-air SEAD workspace with symmetric red-blue command roles", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_contested_air_sead_test",
      workspacePath: contestedAirSeadWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(5);
    expect(scenario.runtime).toMatchObject({
      decisionArchitecture: "hybrid",
      adaptiveTick: { enabled: true, activeTickHz: 2 },
      taskGoal: {
        trackFusion: {
          enabled: true,
          minDistinctTicks: 2,
          maxAgeTicks: 30,
          requireOpposingIff: true,
        },
      },
    });
    expect(scenario.plans?.[0]?.data).toMatchObject({
      planId: "contested-air-sead-s01-v1",
      engagementPolicy: {
        symmetricEvidence: true,
        armEmitterFreshnessTicks: 3,
      },
    });
    expect(
      scenario.agents.find((agent) => agent.agentId === "red-iads-commander")
        ?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(scenario.rules.scenario).toContain("35 个 Instagent");
    expect(scenario.rules.agents).toContain("ARM 只用于正在辐射");
    expect(scenario.rules.memory).toContain("18 枚挂载武器");
    expect(
      scenario.agents.find((agent) => agent.agentId === "blue-air-operations-commander")
        ?.prompt,
    ).toContain("AWACS 支援任务不受 confirmed 敌方航迹门控");
  });

  it("loads the maritime escort workspace with heterogeneous sensor review", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_maritime_escort_asw_test",
      workspacePath: maritimeEscortAswWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(5);
    expect(scenario.plans?.[0]?.data).toMatchObject({
      planId: "maritime-escort-asw-s03-v1",
      sensorPolicy: {
        submarineConfirmationTicks: 2,
        dippingSonarRequiresHover: true,
      },
      escortPolicy: {
        orderedGates: ["gate-start", "gate-mid", "gate-end"],
      },
    });
    expect(
      scenario.agents.find((agent) => agent.agentId === "asw-coordinator")
        ?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(scenario.rules.scenario).toContain("36 个 Instagent");
    expect(scenario.rules.agents).toContain("吊放声呐证据");
    expect(scenario.rules.memory).toContain("20 枚武器");
  });

  it("loads the joint island workspace with landing gates and no-fire review", async () => {
    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_joint_island_operation_test",
      workspacePath: jointIslandOperationWorkspacePath,
    });

    expect(scenario.agents).toHaveLength(5);
    expect(scenario.plans?.[0]?.data).toMatchObject({
      planId: "joint-island-operation-s04-v1",
      roePolicy: {
        enforceNoFireZones: true,
        zones: ["zone-beach", "obj-alpha", "obj-bravo"],
      },
      occupationPolicy: {
        beachHoldTicks: 10,
        objectiveHoldTicks: 60,
      },
    });
    expect(
      scenario.agents.find((agent) => agent.agentId === "landing-force-commander")
        ?.allowedCommands,
    ).toContain("world.entity.command.action");
    expect(scenario.rules.scenario).toContain("41 个 Instagent");
    expect(scenario.rules.agents).toContain("121.78");
    expect(scenario.rules.memory).toContain("occupationAssessment");
  });
});
