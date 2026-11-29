import { describe, expect, it } from "vitest";
import { promises as fs } from "node:fs";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

import { loadSingleAgentContract } from "../../src/agents/agent-md-loader.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const fixturesDir = path.resolve(__dirname, "..", "fixtures", "taskgoal", "agents");

describe("agent-md-loader", () => {
  // AG-01: Load valid frontline agent
  it("AG-01: loads a valid frontline agent and maps snake_case correctly", async () => {
    const filePath = path.join(fixturesDir, "frontline-valid.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    expect(result.contract).toBeDefined();

    const c = result.contract!;
    expect(c.agentId).toBe("frontline-001");
    expect(c.displayName).toBe("Frontline Strike Agent");
    expect(c.authorityLevel).toBe("frontline");
    expect(c.group).toBe("strike-group-alpha");
    expect(c.missionScope).toEqual(["air_strike", "target_engagement"]);
    expect(c.outputPolicy).toEqual(["task_goal.create", "task_goal.update", "task_goal.cancel"]);
    expect(c.sourceFile).toBe(filePath);
    expect(c.sourceHash).toBeDefined();
    expect(c.sourceHash.length).toBe(64); // SHA-256 hex
    expect(c.promptBody.length).toBeGreaterThan(0);

    // Verify inputPolicy mapping
    expect(c.inputPolicy.worldState).toEqual(["tracks", "targets"]);
    expect(c.inputPolicy.events).toEqual(["world.entity.command.action"]);
    expect(c.inputPolicy.taskGoals).toBe("own");
    expect(c.inputPolicy.executorCatalog).toEqual(["air_strike_executor", "target_binding_executor"]);
    expect(c.inputPolicy.memory).toBe("session");

    // Verify canUpdate mapping
    expect(c.canUpdate.ownTaskGoals).toBe(true);
    expect(c.canUpdate.groupTaskGoals).toBe(false);
    expect(c.canUpdate.allTaskGoals).toBe(false);

    // Verify other fields
    expect(c.requiresReviewFor).toEqual(["high_risk_executor"]);
    expect(c.failureStrategy).toEqual(["replan", "escalate"]);
    expect(c.memoryScope).toBe("session");
  });

  // AG-02: Missing agent_id
  it("AG-02: errors when agent_id is missing", async () => {
    const filePath = path.join(fixturesDir, "missing-agent-id.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.contract).toBeUndefined();
    expect(result.error).toBeDefined();
    expect(result.error!.code).toBe("agent_md_missing_agent_id");
    expect(result.error!.filePath).toBe(filePath);
    expect(result.error!.message).toContain("agent_id");
  });

  it("loads legacy camelCase runtime agent frontmatter without TaskGoal warnings", async () => {
    const filePath = path.join(fixturesDir, "legacy-camel-valid.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    expect(result.contract).toMatchObject({
      agentId: "legacy-fire-observer",
      authorityLevel: "frontline",
      group: "emergency_response",
      missionScope: ["emergency_response", "fire_source_observer", "state"],
      outputPolicy: ["task_goal.create", "task_goal.update"],
    });
    expect(result.contract?.inputPolicy.events).toEqual(["world.events"]);
    expect(result.contract?.inputPolicy.worldState).toEqual([]);
  });

  it("maps legacy executor_catalog wildcard token to all executors", async () => {
    const dir = await fs.mkdtemp(path.join(os.tmpdir(), "agent-md-loader-"));
    const filePath = path.join(dir, "legacy-executor-wildcard.md");
    await fs.writeFile(filePath, [
      "---",
      "agentId: legacy-commander",
      "kind: dispatcher",
      "role: incident_commander",
      "group: emergency_response",
      "inputs:",
      "  - world.targets",
      "  - executor_catalog.*",
      "outputs:",
      "  - task_goal.create",
      "---",
      "",
      "Legacy commander prompt.",
    ].join("\n"), "utf8");

    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    expect(result.contract?.inputPolicy.executorCatalog).toEqual(["*"]);
    expect(result.contract?.outputPolicy).toEqual(["task_goal.create"]);
  });

  it("maps event subscription frontmatter to the task-goal agent contract", async () => {
    const dir = await fs.mkdtemp(path.join(os.tmpdir(), "agent-md-loader-"));
    const filePath = path.join(dir, "event-subscriber.md");
    await fs.writeFile(filePath, [
      "---",
      "agent_id: event-observer",
      "authority_level: frontline",
      "mission_scope:",
      "  - observation",
      "inputs:",
      "  world_state:",
      "    include:",
      "      - targets",
      "  events:",
      "    include:",
      "      - target_detected",
      "    subscriptions:",
      "      - id: fire-detection",
      "        event_types:",
      "          - target_detected",
      "        target_entity_types:",
      "          - fire_source",
      "        source_entity_types:",
      "          - uav",
      "        dedupe_key: targetId+sourceAgentId",
      "        debounce_ticks: 3",
      "        max_batch_size: 4",
      "  task_goals:",
      "    include: all",
      "  executor_catalog:",
      "    include:",
      "      - '*'",
      "outputs:",
      "  - task_goal.create",
      "  - task_goal.update",
      "---",
      "",
      "Event subscriber prompt.",
    ].join("\n"), "utf8");

    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    expect(result.contract?.inputPolicy.eventSubscriptions).toEqual([
      {
        id: "fire-detection",
        eventTypes: ["target_detected"],
        entityTypes: [],
        sourceEntityTypes: ["uav"],
        targetEntityTypes: ["fire_source"],
        phases: [],
        priority: 50,
        debounceTicks: 3,
        dedupeKey: "targetId+sourceAgentId",
        maxBatchSize: 4,
      },
    ]);
  });

  // AG-03: Invalid authority_level
  it("AG-03: errors when authority_level is invalid", async () => {
    const filePath = path.join(fixturesDir, "invalid-authority.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.contract).toBeUndefined();
    expect(result.error).toBeDefined();
    expect(result.error!.code).toBe("agent_md_invalid_authority_level");
    expect(result.error!.filePath).toBe(filePath);
    expect(result.error!.message).toContain("authority_level");
    expect(result.error!.message).toContain("commander");
  });

  // AG-04: Empty body
  it("AG-04: errors when prompt body is empty", async () => {
    const filePath = path.join(fixturesDir, "empty-body.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.contract).toBeUndefined();
    expect(result.error).toBeDefined();
    expect(result.error!.code).toBe("agent_md_empty_body");
    expect(result.error!.filePath).toBe(filePath);
  });

  // AG-05: sourceHash stability
  it("AG-05: sourceHash is stable for the same file", async () => {
    const filePath = path.join(fixturesDir, "frontline-valid.md");
    const result1 = await loadSingleAgentContract(filePath);
    const result2 = await loadSingleAgentContract(filePath);

    expect(result1.contract!.sourceHash).toBe(result2.contract!.sourceHash);
  });

  // AG-06: sourceHash reflects content changes
  it("AG-06: sourceHash changes when body differs", async () => {
    const frontline = await loadSingleAgentContract(
      path.join(fixturesDir, "frontline-valid.md"),
    );
    const coordinator = await loadSingleAgentContract(
      path.join(fixturesDir, "coordinator-valid.md"),
    );

    expect(frontline.contract!.sourceHash).not.toBe(
      coordinator.contract!.sourceHash,
    );
  });

  // AG-07: Input policy defaults
  it("AG-07: defaults for optional input policy fields are applied", async () => {
    const result = await loadSingleAgentContract(
      path.join(fixturesDir, "frontline-valid.md"),
    );
    const c = result.contract!;

    // The frontline agent explicitly specifies values; verify schema defaults are overwritten by explicit values
    expect(c.inputPolicy.taskGoals).toBe("own");
    expect(c.inputPolicy.memory).toBe("session");
  });

  // AG-08: Load coordinator agent
  it("AG-08: loads a coordinator agent with correct group permissions", async () => {
    const filePath = path.join(fixturesDir, "coordinator-valid.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    const c = result.contract!;
    expect(c.agentId).toBe("coordinator-001");
    expect(c.authorityLevel).toBe("coordinator");
    expect(c.group).toBe("strike-group-alpha");
    expect(c.canUpdate.ownTaskGoals).toBe(true);
    expect(c.canUpdate.groupTaskGoals).toBe(true);
    expect(c.canUpdate.allTaskGoals).toBe(false);
    expect(c.inputPolicy.taskGoals).toBe("group");
  });

  // Load supervisor agent
  it("loads a supervisor agent with full permissions", async () => {
    const filePath = path.join(fixturesDir, "supervisor-valid.md");
    const result = await loadSingleAgentContract(filePath);

    expect(result.error).toBeUndefined();
    const c = result.contract!;
    expect(c.agentId).toBe("supervisor-001");
    expect(c.authorityLevel).toBe("supervisor");
    expect(c.canUpdate.ownTaskGoals).toBe(true);
    expect(c.canUpdate.groupTaskGoals).toBe(true);
    expect(c.canUpdate.allTaskGoals).toBe(true);
    expect(c.inputPolicy.taskGoals).toBe("all");
    expect(c.failureStrategy).toEqual(["replan", "switch_executor", "split_goal", "escalate"]);
  });
});
