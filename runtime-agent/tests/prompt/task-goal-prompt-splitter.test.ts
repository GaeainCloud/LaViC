import { describe, expect, it } from "vitest";

import {
  buildManualPromptEnvelope,
  outputSchemaHintForStage,
} from "../../src/prompt/prompt-envelope-builder.js";
import { splitTaskGoalPromptForCache } from "../../src/prompt/task-goal-prompt-splitter.js";

describe("task-goal-prompt-splitter", () => {
  it("keeps the operator's final objective in the dynamic payload", () => {
    const first = buildTaskGoalEnvelope("# Role\n本方参谋规则\n# Final Global Goal (operator objective; preserve its intent)\n目标甲\n# Current World State\n状态一");
    const second = buildTaskGoalEnvelope("# Role\n本方参谋规则\n# Final Global Goal (operator objective; preserve its intent)\n目标乙\n# Current World State\n状态二");
    expect(first.stablePrefixHash).toBe(second.stablePrefixHash);
    expect(first.dynamicPayloadHash).not.toBe(second.dynamicPayloadHash);
  });
  it("moves reusable TaskGoal AgentLoop prompt sections into the stable prefix", () => {
    const split = splitTaskGoalPromptForCache(samplePrompt({
      agentRunId: "run-a",
      parentGlobalGoalId: "global-a",
      targetId: "fire-source-a",
    }));
    const stableText = split.stableSections
      .map((section) => `${section.title}\n${section.content}`)
      .join("\n\n");

    expect(split.stats.stableSectionTitles).toEqual([
      "Available Executors",
      "Output",
      "TaskGoal Agent Contract",
    ]);
    expect(split.stats.dynamicSectionTitles).toEqual([
      "Event Trigger",
      "Current TaskGoals",
      "Current World State",
      "Recent Events",
      "Session Memory",
      "TaskGoal Output Dynamic Values",
    ]);
    expect(stableText).toContain("# Role");
    expect(stableText).toContain("# Available Executors");
    expect(stableText).toContain("# Output");
    expect(stableText.indexOf("# Available Executors")).toBeLessThan(stableText.indexOf("# Role"));
    expect(stableText.indexOf("# Output")).toBeLessThan(stableText.indexOf("# Role"));
    expect(stableText).toContain("<current parentGlobalGoalId>");
    expect(stableText).toContain("<current sourceAgentRunId>");
    expect(stableText).not.toContain("global-a");
    expect(stableText).not.toContain("run-a");
    expect(split.dynamicPayload).toContain("# Current World State");
    expect(split.dynamicPayload).toContain("fire-source-a");
    expect(split.dynamicPayload).toContain('"parentGlobalGoalId": "global-a"');
    expect(split.dynamicPayload).toContain('"sourceAgentRunId": "run-a"');
  });

  it("keeps the stable prefix hash unchanged when only dynamic runtime context changes", () => {
    const first = buildTaskGoalEnvelope(samplePrompt({
      agentRunId: "run-a",
      parentGlobalGoalId: "global-a",
      targetId: "fire-source-a",
    }));
    const second = buildTaskGoalEnvelope(samplePrompt({
      agentRunId: "run-b",
      parentGlobalGoalId: "global-b",
      targetId: "fire-source-b",
    }));

    expect(second.stablePrefixHash).toBe(first.stablePrefixHash);
    expect(second.dynamicPayloadHash).not.toBe(first.dynamicPayloadHash);
    expect(second.cacheKey).toBe(first.cacheKey);
  });
});

function buildTaskGoalEnvelope(prompt: string) {
  const split = splitTaskGoalPromptForCache(prompt);
  return buildManualPromptEnvelope({
    workspaceId: "task-goal-agent-loop",
    recordSig: "task-goal-agent-loop",
    agentId: "task-goal-agent-loop",
    stage: "task_goal",
    model: "planner-model",
    temperature: 0.2,
    stableSections: [
      {
        title: "系统",
        content: [
          "你是 runtime-agent 的 TaskGoal 决策 AgentLoop。",
          "只返回 JSON，不要输出 markdown。",
          "输出必须满足用户提示中的 TaskGoalPatch 约束。",
          'JSON schema hint: {"type":"object","properties":{"patches":{"type":"array"}}}',
        ].join("\n"),
      },
      ...split.stableSections,
    ],
    dynamicPayload: split.dynamicPayload,
    outputSchemaHint: outputSchemaHintForStage("task_goal"),
  });
}

function samplePrompt(input: {
  agentRunId: string;
  parentGlobalGoalId: string;
  targetId: string;
}): string {
  return [
    "# Role",
    "You are a fire suppression coordinator.",
    "",
    "# Event Trigger",
    JSON.stringify({
      id: `event-${input.targetId}`,
      globalGoalId: input.parentGlobalGoalId,
      eventTypes: ["fire.detected"],
      entityIds: [input.targetId],
    }, null, 2),
    "",
    "# Current TaskGoals",
    `- tg-${input.targetId} (validating): observe ${input.targetId} [owner: uav-observer, group: fire]`,
    "",
    "# Current World State",
    JSON.stringify({
      fireSourceId: input.targetId,
      intensity: input.targetId.endsWith("b") ? "high" : "medium",
    }, null, 2),
    "",
    "# Recent Events",
    JSON.stringify([
      { id: `evt-${input.targetId}`, type: "fire.detected", targetId: input.targetId },
    ], null, 2),
    "",
    "# Available Executors",
    "- runtime-action:uav-001:NewHeading: action=NewHeading; instance=uav-001; description=Move UAV [risk: low]",
    "- runtime-action:water-bomber-001:DropWater: action=DropWater; instance=water-bomber-001; description=Drop water [risk: high]",
    "",
    "# Session Memory",
    `last_focus=${input.targetId}`,
    "",
    "# Output",
    "Respond with a JSON object containing:",
    "- `patches`: array of TaskGoalPatch operations (create/update/cancel)",
    "- `notes`: array of reasoning strings",
    "For create, use exactly this shape:",
    JSON.stringify({
      op: "create",
      taskGoalId: "<stable-goal-id>",
      parentGlobalGoalId: input.parentGlobalGoalId,
      ownerAgentId: "uav-observer",
      group: "fire",
      authorityLevel: "frontline",
      objective: "<operator-readable objective>",
      executorId: "<one of Available Executors>",
      executorParams: { action: "<runtime-action-keyword>", targetId: "<target-id>" },
      preconditions: {},
      successCriteria: {},
      dependsOn: [],
      priority: 50,
      trigger: { type: "immediate" },
      sourceAgentRunId: input.agentRunId,
      reason: "<why this goal is needed now>",
    }, null, 2),
    "You are authorized to: task_goal.create, task_goal.update",
    "Authority: frontline, Group: fire",
  ].join("\n");
}
