import type { AgentSpec } from "../schemas/agent-spec.js";

import type { LlmTask } from "./types.js";
import { extractNumberByLabels } from "./shared.js";

export function isStrikeObserverRole(agent: AgentSpec): boolean {
  return (
    agent.role.includes("strike_target_observer") ||
    agent.role.includes("air_ground_target_observer") ||
    agent.agentId.includes("strike-observer")
  );
}

export function isStrikeCommanderRole(agent: AgentSpec): boolean {
  return (
    agent.role.includes("air_ground_strike_commander") ||
    agent.role.includes("strike_commander") ||
    agent.agentId.includes("strike-commander")
  );
}

export function isStrikeReviewerRole(agent: AgentSpec): boolean {
  return (
    agent.role.includes("strike_safety_reviewer") ||
    agent.role.includes("strike_reviewer") ||
    agent.agentId.includes("strike-reviewer")
  );
}

export function extractStrikeFlightProfile(task: LlmTask) {
  const combinedText = [
    task.agent.prompt,
    task.agent.memory,
    task.agent.user,
    task.scenario.rules.memory,
    task.scenario.rules.user,
  ]
    .filter((value) => value.length > 0)
    .join("\n");

  return {
    speed: extractNumberByLabels(combinedText, ["speed", "速度"], 300),
    heading: extractNumberByLabels(combinedText, ["heading", "航向"], 110),
    height: extractNumberByLabels(combinedText, ["height", "altitude", "高度"], 3000),
  };
}
