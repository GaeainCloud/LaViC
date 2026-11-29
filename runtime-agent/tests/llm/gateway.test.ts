import http from "node:http";

import { afterEach, describe, expect, it, vi } from "vitest";

import {
  LlmGateway,
  resolveThinkingModeForRequest,
} from "../../src/llm/gateway.js";
import type { PromptEnvelope } from "../../src/prompt/prompt-envelope.js";
import type { RuntimeAgentConfig } from "../../src/schemas/runtime.js";

describe("LlmGateway", () => {
  const servers: http.Server[] = [];

  afterEach(async () => {
    await Promise.all(
      servers.map(
        (server) =>
          new Promise<void>((resolve, reject) => {
            server.close((error) => {
              if (error) reject(error);
              else resolve();
            });
          }),
      ),
    );
    servers.length = 0;
  });

  it("sends a prompt envelope and records cache-aware usage", async () => {
    let capturedBody = "";
    const server = http.createServer((request, response) => {
      request.on("data", (chunk) => {
        capturedBody += chunk.toString();
      });
      request.on("end", () => {
        response.setHeader("content-type", "application/json");
        response.end(JSON.stringify({
          choices: [{ finish_reason: "stop", message: { content: '{"ok":true}' } }],
          usage: {
            prompt_tokens: 100,
            completion_tokens: 10,
            total_tokens: 110,
            prompt_tokens_details: {
              cached_tokens: 80,
            },
            completion_tokens_details: {
              reasoning_tokens: 7,
            },
          },
        }));
      });
    });
    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);
    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const gateway = new LlmGateway(config(`http://127.0.0.1:${address.port}`));
    const usage = vi.fn();
    gateway.setUsageCallback(usage);
    const result = await gateway.runPromptEnvelope(envelope, {
      debugContext: {
        roundId: "round-1",
        kind: "proposal",
        recordSig: "sr_gateway",
        agentId: "agent-a",
        tickId: 1,
      },
    });

    expect(result.content).toBe('{"ok":true}');
    expect(JSON.parse(capturedBody).messages).toHaveLength(2);
    expect(usage).toHaveBeenCalledWith(expect.objectContaining({
      cachedPromptTokens: 80,
      uncachedPromptTokens: 20,
      reasoningTokens: 7,
      visibleCompletionTokens: 3,
      cacheKey: "cache-key",
      stablePrefixHash: "stable",
      dynamicPayloadHash: "dynamic",
      finishReason: "stop",
    }));
  });

  it("waits for the first in-flight request for a cacheKey before sending concurrent warmup requests", async () => {
    let requestCount = 0;
    const pendingResponses: http.ServerResponse[] = [];
    const server = http.createServer((request, response) => {
      request.resume();
      request.on("end", () => {
        requestCount += 1;
        pendingResponses.push(response);
      });
    });
    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);
    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const gateway = new LlmGateway(config(`http://127.0.0.1:${address.port}`));
    const first = gateway.runPromptEnvelope(envelopeForCacheKey("cache-key-warm-barrier", "dynamic-1"), {
      debugContext: {
        roundId: "round-warm-1",
        kind: "agent_loop",
        recordSig: "sr_gateway",
        agentId: "agent-a",
        tickId: 1,
      },
    });
    await waitFor(() => requestCount === 1);

    const second = gateway.runPromptEnvelope(envelopeForCacheKey("cache-key-warm-barrier", "dynamic-2"), {
      debugContext: {
        roundId: "round-warm-2",
        kind: "agent_loop",
        recordSig: "sr_gateway",
        agentId: "agent-a",
        tickId: 2,
      },
    });
    await delay(25);
    expect(requestCount).toBe(1);

    respondOk(pendingResponses.shift()!);
    await first;
    await waitFor(() => requestCount === 2);
    respondOk(pendingResponses.shift()!);
    await second;

    const third = gateway.runPromptEnvelope(envelopeForCacheKey("cache-key-warm-barrier", "dynamic-3"), {
      debugContext: {
        roundId: "round-warm-3",
        kind: "agent_loop",
        recordSig: "sr_gateway",
        agentId: "agent-a",
        tickId: 3,
      },
    });
    const fourth = gateway.runPromptEnvelope(envelopeForCacheKey("cache-key-warm-barrier", "dynamic-4"), {
      debugContext: {
        roundId: "round-warm-4",
        kind: "agent_loop",
        recordSig: "sr_gateway",
        agentId: "agent-a",
        tickId: 4,
      },
    });
    await waitFor(() => requestCount === 4);
    respondOk(pendingResponses.shift()!);
    respondOk(pendingResponses.shift()!);
    await Promise.all([third, fourth]);
  });

  it("sends explicit thinking and max token controls", async () => {
    let capturedBody = "";
    const server = http.createServer((request, response) => {
      request.on("data", (chunk) => {
        capturedBody += chunk.toString();
      });
      request.on("end", () => respondOk(response));
    });
    await new Promise<void>((resolve) => {
      server.listen(0, "127.0.0.1", () => resolve());
    });
    servers.push(server);
    const address = server.address();
    if (!address || typeof address === "string") {
      throw new Error("expected TCP address");
    }

    const gateway = new LlmGateway(config(
      `http://127.0.0.1:${address.port}`,
      { thinkingMode: "disabled", maxCompletionTokens: 1536 },
    ));
    await gateway.runPromptEnvelope(
      envelopeForCacheKey("cache-key-output-controls", "dynamic-controls"),
      {
        maxCompletionTokens: 512,
        debugContext: {
          roundId: "round-output-controls",
          kind: "agent_loop",
          recordSig: "sr_gateway",
          agentId: "agent-a",
          tickId: 5,
        },
      },
    );

    expect(JSON.parse(capturedBody)).toMatchObject({
      thinking: { type: "disabled" },
      max_tokens: 512,
    });
  });

  it.each([
    [200, { choices: [{ message: { content: "" } }], usage: { prompt_tokens: 17, completion_tokens: 3 } }, "failed", 20],
    [429, { usage: { prompt_tokens: 8, completion_tokens: 0 } }, "failed", 8],
    [200, { choices: [{ message: { content: "{}" } }] }, "completed", null],
  ])("reports real request attempts and usage even when response validation fails (%i)", async (status, body, expected, total) => {
    const server = http.createServer((req, res) => { req.resume(); req.on("end", () => { res.writeHead(status, { "content-type": "application/json" }); res.end(JSON.stringify(body)); }); });
    await new Promise<void>(resolve => server.listen(0, "127.0.0.1", resolve)); servers.push(server);
    const address = server.address() as { port: number };
    const gateway = new LlmGateway(config(`http://127.0.0.1:${address.port}`)); const onRequest = vi.fn();
    const job = gateway.runPromptEnvelope(envelopeForCacheKey(`attempt-${status}-${expected}`, "request"), {
      debugContext: { roundId: "attempt", kind: "agent_loop", recordSig: "record", agentId: "agent-a", tickId: 1 },
      requestContext: { agentRunId: "run-1", agentId: "agent-a", onRequest },
    });
    if (expected === "failed") await expect(job).rejects.toThrow(); else await job;
    expect(onRequest).toHaveBeenCalledTimes(2);
    const [start, end] = onRequest.mock.calls.map(([r]) => r);
    expect(start).toMatchObject({ status: "running", agentRunId: "run-1", tokens: { total: null } });
    expect(end).toMatchObject({ requestId: start.requestId, status: expected, tokens: { total } });
    expect(JSON.stringify(end)).not.toContain("Authorization");
  });

  it("auto-disables thinking only for the official DeepSeek V4 endpoint", () => {
    expect(resolveThinkingModeForRequest({
      baseUrl: "https://api.deepseek.com/v1",
      model: "deepseek-v4-flash",
      configuredMode: "auto",
    })).toBe("disabled");
    expect(resolveThinkingModeForRequest({
      baseUrl: "https://compatible.example/v1",
      model: "deepseek-v4-flash",
      configuredMode: "auto",
    })).toBeUndefined();
    expect(resolveThinkingModeForRequest({
      baseUrl: "https://api.deepseek.com/v1",
      model: "deepseek-v4-flash",
      configuredMode: "provider-default",
    })).toBeUndefined();
  });
});

const envelope: PromptEnvelope = {
  workspaceId: "/tmp/workspace",
  recordSig: "sr_gateway",
  agentId: "agent-a",
  stage: "proposal",
  model: "model-a",
  schemaVersion: "v1",
  cacheKey: "cache-key",
  stablePrefixHash: "stable",
  dynamicPayloadHash: "dynamic",
  requestBodyChars: 100,
  stablePrefix: [{ role: "system", content: "stable" }],
  dynamicPayload: { tickId: 1 },
  outputSchemaHint: "{}",
};

function envelopeForCacheKey(cacheKey: string, dynamicPayloadHash: string): PromptEnvelope {
  return {
    ...envelope,
    cacheKey,
    stablePrefixHash: `${cacheKey}:stable`,
    dynamicPayloadHash,
    dynamicPayload: { tickId: dynamicPayloadHash },
  };
}

function respondOk(response: http.ServerResponse): void {
  response.setHeader("content-type", "application/json");
  response.end(JSON.stringify({
    choices: [{ message: { content: '{"ok":true}' } }],
    usage: {
      prompt_tokens: 100,
      completion_tokens: 10,
      total_tokens: 110,
      prompt_tokens_details: {
        cached_tokens: 80,
      },
    },
  }));
}

function delay(ms: number): Promise<void> {
  return new Promise((resolve) => setTimeout(resolve, ms));
}

async function waitFor(predicate: () => boolean, timeoutMs = 1000): Promise<void> {
  const startedAt = Date.now();
  while (Date.now() - startedAt < timeoutMs) {
    if (predicate()) return;
    await delay(5);
  }
  throw new Error("timed out waiting for condition");
}

function config(
  baseUrl: string,
  llmOverrides: Partial<RuntimeAgentConfig["llm"]> = {},
): RuntimeAgentConfig {
  return {
    server: { host: "127.0.0.1", port: 8096 },
    controlPlane: {
      baseUrl: "http://127.0.0.1:3013",
      requestTimeoutMs: 1000,
      reconnectDelayMs: 1000,
    },
    runtime: {
      defaultTickHz: 1,
      snapshotCacheMs: 300,
      proposalTimeoutMs: 300,
      reviewTimeoutMs: 150,
    },
    models: {
      defaults: {
        planner: "model-a",
        reviewer: "model-a",
        extractor: "model-a",
      },
    },
    llm: {
      provider: "openai-compatible",
      baseUrl,
      apiKeyEnv: "OPENAI_API_KEY",
      apiKey: "test-key",
      temperature: 0.2,
      ...llmOverrides,
    },
    logging: {
      level: "info",
      auditFilePath: "/tmp/runtime-agent-gateway.audit",
    },
    workspaces: {
      root: "/tmp",
    },
  };
}
