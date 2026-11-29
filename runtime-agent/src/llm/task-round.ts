import type { LlmTask } from "./types.js";

export let llmRoundCounter = 0;

export function nextLlmRoundId(task: LlmTask) {
  llmRoundCounter += 1;
  return `${task.kind}:${task.agent.agentId}:${task.tickId}:${llmRoundCounter}`;
}
