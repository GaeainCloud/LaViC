import { randomUUID } from "node:crypto";
import { readTokenCounts, unknownTokens, type ModelRequestRecord } from "./request-telemetry.js";
import type { RuntimeAgentConfig } from "../schemas/runtime.js";
import type { PromptEnvelope } from "../prompt/prompt-envelope.js";
import {
  renderPromptEnvelopeRequestBody,
  measureRenderedPromptEnvelope,
} from "../prompt/prompt-renderer.js";
import { truncateText } from "./shared.js";
import { writeLlmDebugEntry } from "./debug-log.js";
import type { LlmUsageRecord } from "./types.js";
import {
  buildLlmUsageRecord,
  type OpenAiCompatibleUsage,
} from "./usage-telemetry.js";

export type LlmGatewayResult = {
  content: string;
  payload: {
    choices?: Array<{
      finish_reason?: string;
      message?: { content?: string };
    }>;
    usage?: OpenAiCompatibleUsage;
  };
  usageRecord: LlmUsageRecord;
};

export type LlmGatewayDebugContext = {
  roundId: string;
  traceId?: string;
  kind: string;
  recordSig: string;
  agentId: string;
  role?: string;
  tickId: number;
};

type CacheWarmSlot = {
  promise: Promise<void>;
  release(success: boolean): void;
};

const warmedCacheKeys = new Set<string>();
const cacheWarmSlots = new Map<string, CacheWarmSlot>();

export class LlmGateway {
  #baseUrl: string;
  #apiKey: string;
  #temperature: number;
  #provider: string;
  #thinkingMode: NonNullable<RuntimeAgentConfig["llm"]["thinkingMode"]>;
  #maxCompletionTokens?: number;
  #usageCallback: ((record: LlmUsageRecord) => void) | null = null;

  constructor(config: RuntimeAgentConfig) {
    const apiKey = config.llm.apiKey ?? process.env[config.llm.apiKeyEnv];
    if (!apiKey) {
      throw new Error(
        `missing api key for llm provider; expected ${config.llm.apiKeyEnv}`,
      );
    }
    this.#baseUrl = config.llm.baseUrl.replace(/\/$/, "");
    this.#apiKey = apiKey;
    this.#temperature = config.llm.temperature;
    this.#provider = config.llm.provider;
    this.#thinkingMode = config.llm.thinkingMode ?? "auto";
    this.#maxCompletionTokens = config.llm.maxCompletionTokens;
  }

  setUsageCallback(callback: ((record: LlmUsageRecord) => void) | null): void {
    this.#usageCallback = callback;
  }

  async runPromptEnvelope(
    envelope: PromptEnvelope,
    options: {
      abortSignal?: AbortSignal;
      debugContext: LlmGatewayDebugContext;
      temperature?: number;
      maxCompletionTokens?: number;
      decisionReason?: string;
      startedAt?: number;
      requestContext?: { agentRunId: string; agentId: string; onRequest: (record: ModelRequestRecord) => void };
    },
  ): Promise<LlmGatewayResult> {
    const startedAt = options.startedAt ?? Date.now();
    const temperature = options.temperature ?? this.#temperature;
    const thinkingMode = this.#resolveThinkingMode(envelope);
    const maxCompletionTokens = minimumPositiveInteger(
      this.#maxCompletionTokens,
      options.maxCompletionTokens,
    );
    const requestBody = renderPromptEnvelopeRequestBody(envelope, {
      temperature,
      responseFormat: { type: "json_object" },
      thinkingMode,
      maxTokens: maxCompletionTokens,
    });
    const rendered = measureRenderedPromptEnvelope(envelope, {
      temperature,
      responseFormat: { type: "json_object" },
      thinkingMode,
      maxTokens: maxCompletionTokens,
    });
    const cacheWarmSlot = await this.#acquireCacheWarmSlot({
      envelope,
      context: options.debugContext,
      model: envelope.model,
      abortSignal: options.abortSignal,
    });
    let success = false;
    let request: ModelRequestRecord | undefined;
    const publish = () => { if (request) options.requestContext?.onRequest(structuredClone(request)); };
    try {
      await this.#writeDebug({
        context: options.debugContext,
        stage: "request",
        model: envelope.model,
        payload: {
          model: envelope.model,
          promptStats: rendered.promptStats,
          cacheKey: envelope.cacheKey,
          stablePrefixHash: envelope.stablePrefixHash,
          dynamicPayloadHash: envelope.dynamicPayloadHash,
          outputSchemaHint: envelope.outputSchemaHint,
        },
      });
      await this.#writeDebug({
        context: options.debugContext,
        stage: "request_full",
        model: envelope.model,
        payload: {
          model: envelope.model,
          temperature,
          thinkingMode: thinkingMode ?? "provider-default",
          maxCompletionTokens: maxCompletionTokens ?? null,
          promptStats: rendered.promptStats,
          cacheKey: envelope.cacheKey,
          stablePrefixHash: envelope.stablePrefixHash,
          dynamicPayloadHash: envelope.dynamicPayloadHash,
          stablePrefix: rendered.stablePrefix,
          dynamicPayload: rendered.dynamicPayload,
          requestBody,
        },
      });

      request = { requestId: randomUUID(), agentRunId: options.requestContext?.agentRunId ?? options.debugContext.roundId,
        agentId: options.requestContext?.agentId ?? envelope.agentId, model: envelope.model, provider: this.#provider,
        attempt: 1, status: "running", startedAt: Date.now(), tokens: unknownTokens() };
      publish(); // Record the attempt before transport, independently of JSON/model parsing.
      const response = await fetch(`${this.#baseUrl}/chat/completions`, {
        method: "POST",
        headers: {
          "content-type": "application/json",
          authorization: `Bearer ${this.#apiKey}`,
        },
        body: JSON.stringify(requestBody),
        signal: options.abortSignal,
      });
      if (!response.ok) {
        const errorText = await response.text().catch(() => "");
        try { request.tokens = readTokenCounts(JSON.parse(errorText)?.usage); } catch { /* body is not structured usage */ }
        await this.#writeDebug({
          context: options.debugContext,
          stage: "error",
          model: envelope.model,
          payload: {
            status: response.status,
            statusText: response.statusText,
            body: truncateText(errorText, 4000),
            cacheKey: envelope.cacheKey,
            stablePrefixHash: envelope.stablePrefixHash,
            dynamicPayloadHash: envelope.dynamicPayloadHash,
          },
        });
        throw new Error(
          `llm provider request failed: ${response.status}${errorText ? ` ${truncateText(errorText, 400)}` : ""}`,
        );
      }

      const bodyReadStartedAt = Date.now();
      let payload: LlmGatewayResult["payload"];
      try {
        payload = (await response.json()) as LlmGatewayResult["payload"];
      } catch (error) {
        await this.#writeDebug({
          context: options.debugContext,
          stage: "http_body_error",
          model: envelope.model,
          payload: {
            durationMs: Date.now() - bodyReadStartedAt,
            taskElapsedMs: Date.now() - startedAt,
            status: response.status,
            statusText: response.statusText,
            message: error instanceof Error ? error.message : String(error),
            cacheKey: envelope.cacheKey,
          },
        });
        throw error;
      }
      request.tokens = readTokenCounts(payload.usage);
      request.finishReason = payload.choices?.[0]?.finish_reason;
      const content = payload.choices?.[0]?.message?.content;
      if (!content) {
        throw new Error("llm provider returned an empty completion");
      }
      success = true;

      await this.#writeDebug({
        context: options.debugContext,
        stage: "http_body",
        model: envelope.model,
        payload: {
          bodyReadDurationMs: Date.now() - bodyReadStartedAt,
          taskElapsedMs: Date.now() - startedAt,
          status: response.status,
          statusText: response.statusText,
          choiceCount: payload.choices?.length ?? 0,
          contentChars: content.length,
          usage: payload.usage ?? null,
          cacheKey: envelope.cacheKey,
          stablePrefixHash: envelope.stablePrefixHash,
          dynamicPayloadHash: envelope.dynamicPayloadHash,
        },
      });
      await this.#writeDebug({
        context: options.debugContext,
        stage: "response_full",
        model: envelope.model,
        payload,
      });

      const usageRecord = buildLlmUsageRecord({
        roundId: options.debugContext.roundId,
        envelope,
        tickId: options.debugContext.tickId,
        provider: this.#provider,
        latencyMs: Date.now() - startedAt,
        usage: payload.usage,
        decisionReason: options.decisionReason,
        finishReason: payload.choices?.[0]?.finish_reason,
      });
      this.#usageCallback?.(usageRecord);
      return { content, payload, usageRecord };
    } catch (error) {
      if (request) {
        request.status = options.abortSignal?.aborted ? "cancelled" : "failed";
        request.error = options.abortSignal?.aborted ? "请求已取消或超时；未返回的用量未知" : "模型请求失败；查看运行诊断";
      }
      throw error;
    } finally {
      cacheWarmSlot.release(success);
      if (request) {
        if (request.status === "running") request.status = success ? "completed" : "failed";
        request.completedAt = Date.now(); request.latencyMs = request.completedAt - request.startedAt; publish();
      }
    }
  }

  #resolveThinkingMode(
    envelope: PromptEnvelope,
  ): "enabled" | "disabled" | undefined {
    return resolveThinkingModeForRequest({
      baseUrl: this.#baseUrl,
      model: envelope.model,
      configuredMode: this.#thinkingMode,
    });
  }

  async #acquireCacheWarmSlot(input: {
    envelope: PromptEnvelope;
    context: LlmGatewayDebugContext;
    model: string;
    abortSignal?: AbortSignal;
  }): Promise<{ release(success: boolean): void }> {
    const { cacheKey } = input.envelope;
    while (true) {
      if (warmedCacheKeys.has(cacheKey)) {
        return { release: () => undefined };
      }

      const existing = cacheWarmSlots.get(cacheKey);
      if (!existing) {
        let releasePromise!: () => void;
        const promise = new Promise<void>((resolve) => {
          releasePromise = resolve;
        });
        const slot: CacheWarmSlot = {
          promise,
          release(success: boolean) {
            if (success) {
              warmedCacheKeys.add(cacheKey);
            }
            if (cacheWarmSlots.get(cacheKey) === slot) {
              cacheWarmSlots.delete(cacheKey);
            }
            releasePromise();
          },
        };
        cacheWarmSlots.set(cacheKey, slot);
        return slot;
      }

      const waitStartedAt = Date.now();
      await this.#writeDebug({
        context: input.context,
        stage: "cache_warm_wait_started",
        model: input.model,
        payload: {
          cacheKey,
          stablePrefixHash: input.envelope.stablePrefixHash,
          dynamicPayloadHash: input.envelope.dynamicPayloadHash,
          reason: "cache_key_warmup_in_flight",
        },
      });
      await waitForCacheWarmSlot(existing.promise, input.abortSignal);
      await this.#writeDebug({
        context: input.context,
        stage: "cache_warm_wait_completed",
        model: input.model,
        payload: {
          cacheKey,
          stablePrefixHash: input.envelope.stablePrefixHash,
          dynamicPayloadHash: input.envelope.dynamicPayloadHash,
          reason: "cache_key_warmup_in_flight",
          waitDurationMs: Date.now() - waitStartedAt,
          warmed: warmedCacheKeys.has(cacheKey),
        },
      });
    }
  }

  async #writeDebug(input: {
    context: LlmGatewayDebugContext;
    stage: string;
    model: string;
    payload: Record<string, unknown> | string;
  }): Promise<void> {
    await writeLlmDebugEntry({
      traceId: input.context.traceId,
      roundId: input.context.roundId,
      stage: input.stage,
      kind: input.context.kind,
      recordSig: input.context.recordSig,
      agentId: input.context.agentId,
      role: input.context.role,
      model: input.model,
      tickId: input.context.tickId,
      payload: input.payload,
    });
  }
}

export function resolveThinkingModeForRequest(input: {
  baseUrl: string;
  model: string;
  configuredMode: NonNullable<RuntimeAgentConfig["llm"]["thinkingMode"]>;
}): "enabled" | "disabled" | undefined {
  if (input.configuredMode === "provider-default") return undefined;
  if (input.configuredMode === "enabled" || input.configuredMode === "disabled") {
    return input.configuredMode;
  }
  try {
    return new URL(input.baseUrl).hostname === "api.deepseek.com" &&
      input.model.startsWith("deepseek-v4-")
      ? "disabled"
      : undefined;
  } catch {
    return undefined;
  }
}

function waitForCacheWarmSlot(
  promise: Promise<void>,
  abortSignal?: AbortSignal,
): Promise<void> {
  if (!abortSignal) return promise;
  if (abortSignal.aborted) {
    return Promise.reject(new Error("llm cache warm wait aborted"));
  }
  return new Promise<void>((resolve, reject) => {
    const onAbort = () => {
      abortSignal.removeEventListener("abort", onAbort);
      reject(new Error("llm cache warm wait aborted"));
    };
    abortSignal.addEventListener("abort", onAbort, { once: true });
    promise.then(() => {
      abortSignal.removeEventListener("abort", onAbort);
      resolve();
    }, (error) => {
      abortSignal.removeEventListener("abort", onAbort);
      reject(error);
    });
  });
}

function minimumPositiveInteger(
  ...values: Array<number | undefined>
): number | undefined {
  const valid = values.filter((value): value is number =>
    Number.isInteger(value) && Number(value) > 0
  );
  return valid.length > 0 ? Math.min(...valid) : undefined;
}
