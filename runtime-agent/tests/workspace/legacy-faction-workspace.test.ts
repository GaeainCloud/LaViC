import path from "node:path";
import { mkdtemp, cp, appendFile, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import { describe, expect, it } from "vitest";
import { loadScenarioWorkspace } from "../../src/workspace/loader.js";
import { loadAgentContracts } from "../../src/agents/agent-md-loader.js";

describe("original TaskGoal loop with agent-contract workspace", () => {
  it("loads the red decision roles and keeps their contracts on the original loop", async () => {
    const workspacePath = path.join(process.cwd(), "examples", "workspace-red-timeline-observer");
    const scenario = await loadScenarioWorkspace({ recordSig: "arbitrary-engine-run", workspacePath });
    const contracts = await loadAgentContracts(workspacePath);
    expect(scenario.recordSig).toBe("arbitrary-engine-run");
    expect(scenario.workspaceVersion).toMatch(/^[a-f0-9]{64}$/);
    expect(scenario.runtime.taskGoal?.decisionLoop).toBe("task_goal");
    expect(scenario.runtime.taskGoal?.trackFusion).toMatchObject({
      enabled: true,
      confirmationMode: "ooda_update",
      requireOpposingIff: false,
    });
    expect(scenario.runtime.recordSig).toBe("arbitrary-engine-run");
    expect(scenario.workflows[0]?.name).toBe("default");
    expect(scenario.agents.map(agent => agent.agentId).sort()).toEqual(contracts.contracts.map(agent => agent.agentId).sort());
    expect(contracts.errors).toEqual([]);
    expect(contracts.contracts.find(agent => agent.agentId === "red-execution-operator")?.inputPolicy.executorCatalog).toEqual(["*"]);
    const executionSubscriptions = contracts.contracts
      .find(agent => agent.agentId === "red-execution-operator")
      ?.inputPolicy.eventSubscriptions ?? [];
    expect(executionSubscriptions.flatMap(subscription => subscription.eventTypes)).toEqual([
      "command_feedback",
      "task_goal_state_changed",
    ]);
    expect(contracts.contracts.every(agent => !agent.promptBody.includes("shadow"))).toBe(true);
  });

  it("changes the workspace version when decision context changes", async () => {
    const source = path.join(process.cwd(), "examples", "workspace-red-timeline-observer");
    const root = await mkdtemp(path.join(tmpdir(), "runtime-agent-workspace-version-"));
    const workspacePath = path.join(root, "workspace");
    try {
      await cp(source, workspacePath, { recursive: true });
      const before = await loadScenarioWorkspace({ recordSig: "run", workspacePath });
      await appendFile(path.join(workspacePath, "user.md"), "\n本轮版本校验标记。\n");
      const after = await loadScenarioWorkspace({ recordSig: "run", workspacePath });
      expect(after.workspaceVersion).not.toBe(before.workspaceVersion);
    } finally {
      await rm(root, { recursive: true, force: true });
    }
  });
});
