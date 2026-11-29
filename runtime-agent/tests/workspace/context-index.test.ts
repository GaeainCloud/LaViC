import { mkdtemp, mkdir, writeFile } from "node:fs/promises";
import path from "node:path";
import { tmpdir } from "node:os";

import { describe, expect, it } from "vitest";

import { loadScenarioWorkspace } from "../../src/workspace/loader.js";

describe("ScenarioContextIndex", () => {
  it("indexes shared context and can keep shared docs out of agent prompt", async () => {
    const workspacePath = await mkdtemp(path.join(tmpdir(), "runtime-agent-context-index-"));
    await mkdir(path.join(workspacePath, ".agents"), { recursive: true });
    await mkdir(path.join(workspacePath, "plans"), { recursive: true });
    await writeFile(path.join(workspacePath, "runtime.json"), JSON.stringify({
      recordSig: "sr_context_index",
      tickHz: 1,
      scenarioContextIndex: {
        enabled: true,
        legacyAgentPromptCompat: false,
      },
      phases: [],
      agents: ["agent-a"],
      workflows: ["default"],
    }, null, 2));
    await writeFile(path.join(workspacePath, "AGENTS.md"), "shared AGENTS rules");
    await writeFile(path.join(workspacePath, "soul.md"), "shared soul");
    await writeFile(path.join(workspacePath, "user.md"), "shared user");
    await writeFile(path.join(workspacePath, "tools.md"), "shared tools");
    await writeFile(path.join(workspacePath, "memory.md"), "shared memory");
    await writeFile(path.join(workspacePath, "plans", "plan.md"), [
      "---",
      "planId: plan-1",
      "---",
      "plan body",
    ].join("\n"));
    await writeFile(path.join(workspacePath, ".agents", "agent-a.md"), [
      "---",
      "agentId: agent-a",
      "kind: dispatcher",
      "role: dispatcher",
      "---",
      "agent only contract",
    ].join("\n"));

    const scenario = await loadScenarioWorkspace({
      recordSig: "sr_context_index",
      workspacePath,
    });

    expect(scenario.contextIndex?.stableRules.soul?.contentHash).toMatch(/^[a-f0-9]{64}$/);
    expect(scenario.contextIndex?.stableRules.tools?.content).toBe("shared tools");
    expect(Object.keys(scenario.contextIndex?.plans ?? {})).toEqual(["plan-1"]);
    expect(scenario.agents[0].prompt).toContain("# Agent");
    expect(scenario.agents[0].prompt).toContain("agent only contract");
    expect(scenario.agents[0].prompt).not.toContain("# Soul");
    expect(scenario.agents[0].prompt).not.toContain("# Tools");
  });
});
