import type {
  Proposal,
  ReviewDecision,
  RuntimeAgentConfig,
} from "../schemas/runtime.js";

import type { LlmProvider, LlmTask, LlmUsageRecord } from "./types.js";
import { writeProviderDebugLog, type LlmDebugStage } from "./debug-log.js";
import { nextLlmRoundId } from "./task-round.js";
import { parseStructuredJson } from "./json-parser.js";
import { normalizeProposal, normalizeReview } from "./normalizer.js";
import { recoverProposalFromText, recoverReviewFromText } from "./recovery.js";
import {
  validateProposalAgainstSnapshot,
  validateReviewDecisionAgainstSnapshot,
} from "./validator.js";
import { buildPromptEnvelopeForTask } from "../prompt/prompt-envelope-builder.js";
import { LlmGateway, type LlmGatewayResult } from "./gateway.js";
import type { PromptEnvelope } from "../prompt/prompt-envelope.js";

export class OpenAiCompatibleLlmProvider implements LlmProvider {
  #baseUrl: string;
  #apiKey: string;
  #temperature: number;
  #plannerModel: string;
  #reviewerModel: string;
  #requestTimeoutMs: number;
  #usageCallback: ((record: LlmUsageRecord) => void) | null = null;
  #gateway: LlmGateway;

  constructor(config: RuntimeAgentConfig) {
    const apiKey =
      config.llm.apiKey ?? process.env[config.llm.apiKeyEnv];
    if (!apiKey) {
      throw new Error(
        `missing api key for llm provider; expected ${config.llm.apiKeyEnv}`,
      );
    }

    this.#baseUrl = config.llm.baseUrl.replace(/\/$/, "");
    this.#apiKey = apiKey;
    this.#temperature = config.llm.temperature;
    this.#plannerModel = config.models.defaults.planner;
    this.#reviewerModel = config.models.defaults.reviewer;
    this.#requestTimeoutMs = 60000;
    this.#gateway = new LlmGateway(config);
  }

  setUsageCallback(callback: ((record: LlmUsageRecord) => void) | null): void {
    this.#usageCallback = callback;
    this.#gateway.setUsageCallback(callback);
  }

  async runPromptEnvelope(
    envelope: PromptEnvelope,
    options: {
      abortSignal?: AbortSignal;
      debugContext: Parameters<LlmGateway["runPromptEnvelope"]>[1]["debugContext"];
      startedAt?: number;
      decisionReason?: string;
    },
  ): Promise<LlmGatewayResult> {
    return this.#gateway.runPromptEnvelope(envelope, options);
  }

  async runTask(task: LlmTask): Promise<Proposal | ReviewDecision> {
    const startTime = Date.now();
    const roundId = nextLlmRoundId(task);
    const model = task.kind === "proposal" ? this.#plannerModel : this.#reviewerModel;
    const envelope = buildPromptEnvelopeForTask({
      task,
      model,
      temperature: this.#temperature,
    });
    const { content, payload } = await this.#gateway.runPromptEnvelope(envelope, {
      abortSignal: task.abortSignal,
      startedAt: startTime,
      debugContext: {
        roundId,
        traceId: task.traceId,
        kind: task.kind,
        recordSig: task.scenario.recordSig,
        agentId: task.agent.agentId,
        role: task.agent.role,
        tickId: task.tickId,
      },
    });

    await writeProviderDebugLog({
      roundId,
      stage: "raw",
      task,
      model: task.kind === "proposal" ? this.#plannerModel : this.#reviewerModel,
      payload: { content },
    });
    let raw: Record<string, unknown>;
    try {
      const parseStartedAt = Date.now();
      raw = parseStructuredJson(content);
      await writeProviderDebugLog({
        roundId,
        stage: "parse_completed",
        task,
        model,
        payload: {
          durationMs: Date.now() - parseStartedAt,
          taskElapsedMs: Date.now() - startTime,
          topLevelKeys: Object.keys(raw),
        },
      });
    } catch (error) {
      const recovered =
        task.kind === "proposal"
          ? recoverProposalFromText(task, content)
          : recoverReviewFromText(task, content);
      if (!recovered) {
        await writeProviderDebugLog({
          roundId,
          stage: "parse_error",
          task,
          model,
          payload: {
            taskElapsedMs: Date.now() - startTime,
            message: error instanceof Error ? error.message : String(error),
            content,
          },
        });
        await writeProviderDebugLog({
          roundId,
          stage: "error",
          task,
          model,
          payload: {
            message: error instanceof Error ? error.message : String(error),
            content,
          },
        });
        throw error;
      }
      await writeProviderDebugLog({
        roundId,
        stage: "recovered",
        task,
        model,
        payload: recovered as Record<string, unknown>,
      });
      // LLM mode: normalize + validate against snapshot — no mock fallback injection
      if (task.kind === "proposal") {
        const normalizeStartedAt = Date.now();
        const proposal = normalizeProposal(recovered, task);
        const validated = validateProposalAgainstSnapshot(proposal, task);
        await writeProviderDebugLog({
          roundId,
          stage: "normalize_completed",
          task,
          model,
          payload: {
            durationMs: Date.now() - normalizeStartedAt,
            taskElapsedMs: Date.now() - startTime,
            commandCount: validated.commands.length,
            actionCount: validated.actions.length,
            artifactCount: validated.artifacts.length,
          },
        });
        return validated;
      }
      const normalizeStartedAt = Date.now();
      const review = normalizeReview(recovered, task);
      const validated = validateReviewDecisionAgainstSnapshot(review, task);
      await writeProviderDebugLog({
        roundId,
        stage: "normalize_completed",
        task,
        model,
        payload: {
          durationMs: Date.now() - normalizeStartedAt,
          taskElapsedMs: Date.now() - startTime,
          approvedCommandCount: validated.approvedCommands.length,
          approvedActionCount: validated.approvedActions.length,
          rejectedActionCount: validated.rejectedActions.length,
        },
      });
      return validated;
    }

    // LLM mode: normalize + validate against snapshot — no mock fallback injection
    if (task.kind === "proposal") {
      const normalizeStartedAt = Date.now();
      const proposal = normalizeProposal(raw, task);
      const validated = validateProposalAgainstSnapshot(proposal, task);
      await writeProviderDebugLog({
        roundId,
        stage: "normalize_completed",
        task,
        model,
        payload: {
          durationMs: Date.now() - normalizeStartedAt,
          taskElapsedMs: Date.now() - startTime,
          commandCount: validated.commands.length,
          actionCount: validated.actions.length,
          artifactCount: validated.artifacts.length,
        },
      });
      await writeProviderDebugLog({
        roundId,
        stage: "normalized",
        task,
        model: this.#plannerModel,
        payload: validated as Record<string, unknown>,
      });
      return validated;
    }
    const normalizeStartedAt = Date.now();
    const review = normalizeReview(raw, task);
    const validated = validateReviewDecisionAgainstSnapshot(review, task);
    await writeProviderDebugLog({
      roundId,
      stage: "normalize_completed",
      task,
      model,
      payload: {
        durationMs: Date.now() - normalizeStartedAt,
        taskElapsedMs: Date.now() - startTime,
        approvedCommandCount: validated.approvedCommands.length,
        approvedActionCount: validated.approvedActions.length,
        rejectedActionCount: validated.rejectedActions.length,
      },
    });
    await writeProviderDebugLog({
      roundId,
      stage: "normalized",
      task,
      model: this.#reviewerModel,
      payload: validated as Record<string, unknown>,
    });
    return validated;
  }

  async ping(): Promise<{ ok: boolean; latencyMs: number; model: string; error?: string }> {
    const start = Date.now();
    try {
      const controller = new AbortController();
      const timeout = setTimeout(() => controller.abort(), 10_000);
      const response = await fetch(`${this.#baseUrl}/chat/completions`, {
        method: "POST",
        headers: {
          "content-type": "application/json",
          authorization: `Bearer ${this.#apiKey}`,
        },
        body: JSON.stringify({
          model: this.#plannerModel,
          temperature: 0,
          max_tokens: 5,
          messages: [{ role: "user", content: "Reply with only the word: OK" }],
        }),
        signal: controller.signal,
      });
      clearTimeout(timeout);
      const latencyMs = Date.now() - start;
      if (!response.ok) {
        const text = await response.text().catch(() => "");
        return { ok: false, latencyMs, model: this.#plannerModel, error: `HTTP ${response.status}: ${text.slice(0, 200)}` };
      }
      return { ok: true, latencyMs, model: this.#plannerModel };
    } catch (error) {
      return { ok: false, latencyMs: Date.now() - start, model: this.#plannerModel, error: (error as Error).message };
    }
  }

  async #requestCompletion(
    body: Record<string, unknown>,
    abortSignal: AbortSignal | undefined,
    meta: {
      roundId: string;
      task: LlmTask;
      model: string;
    },
  ) {
    let lastError: unknown;
    const url = `${this.#baseUrl}/chat/completions`;
    for (let attempt = 1; attempt <= 2; attempt += 1) {
      if (abortSignal?.aborted) {
        await writeProviderDebugLog({
          roundId: meta.roundId,
          stage: "http_aborted",
          task: meta.task,
          model: meta.model,
          payload: {
            attempt,
            phase: "before_fetch",
            message: "outer abort signal already set",
          },
        });
        throw new Error("llm request aborted");
      }
      const controller = new AbortController();
      let abortReason: "outer" | "request_timeout" | null = null;
      const attemptStartedAt = Date.now();
      const timeout = setTimeout(() => {
        abortReason = "request_timeout";
        controller.abort();
      }, this.#requestTimeoutMs);
      const abortListener = () => {
        abortReason = "outer";
        controller.abort();
      };
      abortSignal?.addEventListener("abort", abortListener, { once: true });
      try {
        await writeProviderDebugLog({
          roundId: meta.roundId,
          stage: "http_start",
          task: meta.task,
          model: meta.model,
          payload: {
            attempt,
            url,
            requestTimeoutMs: this.#requestTimeoutMs,
            outerSignalAborted: abortSignal?.aborted ?? false,
          },
        });
        const response = await fetch(url, {
          method: "POST",
          headers: {
            "content-type": "application/json",
            authorization: `Bearer ${this.#apiKey}`,
          },
          body: JSON.stringify(body),
          signal: controller.signal,
        });
        await writeProviderDebugLog({
          roundId: meta.roundId,
          stage: "http_response",
          task: meta.task,
          model: meta.model,
          payload: {
            attempt,
            durationMs: Date.now() - attemptStartedAt,
            status: response.status,
            statusText: response.statusText,
            ok: response.ok,
          },
        });
        return response;
      } catch (error) {
        const outerAborted = abortSignal?.aborted ?? false;
        const stage: LlmDebugStage =
          outerAborted || abortReason === "outer"
            ? "http_aborted"
            : abortReason === "request_timeout"
              ? "http_timeout"
              : "http_error";
        await writeProviderDebugLog({
          roundId: meta.roundId,
          stage,
          task: meta.task,
          model: meta.model,
          payload: {
            attempt,
            durationMs: Date.now() - attemptStartedAt,
            abortReason,
            willRetry: stage !== "http_aborted" && attempt < 2,
            errorName: error instanceof Error ? error.name : undefined,
            message: error instanceof Error ? error.message : String(error),
          },
        });
        if (abortSignal?.aborted) {
          throw new Error("llm request aborted");
        }
        lastError = error;
        if (attempt === 2) {
          throw error;
        }
      } finally {
        clearTimeout(timeout);
        abortSignal?.removeEventListener("abort", abortListener);
      }
    }

    throw lastError instanceof Error ? lastError : new Error("llm request failed");
  }
}
