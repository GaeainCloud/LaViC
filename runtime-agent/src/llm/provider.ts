import type { RuntimeAgentConfig } from "../schemas/runtime.js";

import { MockLlmProvider } from "./mock-provider.js";
import { OpenAiCompatibleLlmProvider } from "./openai-compatible-provider.js";
import type { LlmProvider } from "./types.js";

export {
  DEFAULT_LLM_DEBUG_FILE,
  resolveLlmDebugFilePath,
  writeLlmDebugEntry,
  writeProviderDebugLog,
  type LlmDebugStage,
} from "./debug-log.js";
export { buildTodoCyclePrompt, buildTodoInitPrompt } from "./todo-prompts.js";
export { MockLlmProvider, buildMockProposal, buildMockReview } from "./mock-provider.js";
export { OpenAiCompatibleLlmProvider } from "./openai-compatible-provider.js";
export { LlmGateway, type LlmGatewayResult } from "./gateway.js";
export { buildLlmUsageRecord, cacheHitRatio } from "./usage-telemetry.js";
export type {
  LlmProvider,
  LlmTask,
  LlmUsageRecord,
  ProposalTask,
  ReviewTask,
  TodoPromptMessage,
} from "./types.js";

export function createLlmProvider(config: RuntimeAgentConfig): LlmProvider {
  return config.llm.provider === "openai-compatible"
    ? new OpenAiCompatibleLlmProvider(config)
    : new MockLlmProvider();
}
