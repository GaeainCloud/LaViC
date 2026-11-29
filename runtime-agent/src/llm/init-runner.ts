import type { LlmProvider } from "./provider.js";
import type { InitLlmRunner } from "../runtime/init-module.js";

/**
 * Build an InitLlmRunner that delegates to the existing LlmProvider.
 * Uses a simple system prompt for entity analysis.
 */
export function buildInitLlmRunner(provider: LlmProvider): InitLlmRunner {
  return {
    async runInitTask(prompt: string): Promise<string> {
      // Use the "init" task kind to request entity capability analysis.
      // The provider's runTask normalizes the response and returns structured content.
      try {
        const taskResult = await provider.runTask({
          kind: "init",
          prompt,
        } as unknown as Parameters<LlmProvider["runTask"]>[0]);
        return String((taskResult as Record<string, unknown>)?.content ?? taskResult ?? "");
      } catch {
        // Fallback: try as a generic completion
        const fallback = await provider.runTask({
          kind: "proposal",
          prompt,
          temperature: 0.1,
        } as unknown as Parameters<LlmProvider["runTask"]>[0]);
        return String((fallback as Record<string, unknown>)?.content ?? fallback ?? "");
      }
    },
  };
}
