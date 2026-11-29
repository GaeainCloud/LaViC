import type { PromptEnvelope, PromptMessage } from "./prompt-envelope.js";
import { deterministicStringify } from "./prompt-fingerprint.js";

export type RenderedPromptEnvelope = {
  messages: Array<{ role: "system" | "user"; content: string }>;
  stablePrefix: string;
  dynamicPayload: string;
  promptStats: {
    systemChars: number;
    userChars: number;
    requestBodyChars: number;
  };
};

export type PromptRequestOptions = {
  temperature: number;
  responseFormat?: { type: "json_object" };
  thinkingMode?: "enabled" | "disabled";
  maxTokens?: number;
};

export function renderStablePrefix(envelope: PromptEnvelope): string {
  return envelope.stablePrefix.map((message) => message.content).join("\n\n");
}

export function renderDynamicPayload(payload: unknown): string {
  return typeof payload === "string"
    ? payload
    : deterministicStringify(payload, 2);
}

export function renderPromptMessages(
  envelope: PromptEnvelope,
): Array<{ role: "system" | "user"; content: string }> {
  return [
    ...envelope.stablePrefix.map((message) => ({
      role: message.role,
      content: message.content,
    })),
    {
      role: "user" as const,
      content: renderDynamicPayload(envelope.dynamicPayload),
    },
  ];
}

export function renderPromptEnvelopeRequestBody(
  envelope: PromptEnvelope,
  options: PromptRequestOptions,
) {
  return {
    model: envelope.model,
    temperature: options.temperature,
    ...(options.responseFormat ? { response_format: options.responseFormat } : {}),
    ...(options.thinkingMode
      ? { thinking: { type: options.thinkingMode } }
      : {}),
    ...(options.maxTokens !== undefined
      ? { max_tokens: options.maxTokens }
      : {}),
    messages: renderPromptMessages(envelope),
  };
}

export function measureRenderedPromptEnvelope(
  envelope: PromptEnvelope,
  options: PromptRequestOptions,
): RenderedPromptEnvelope {
  const requestBody = renderPromptEnvelopeRequestBody(envelope, options);
  const stablePrefix = renderStablePrefix(envelope);
  const dynamicPayload = renderDynamicPayload(envelope.dynamicPayload);
  return {
    messages: requestBody.messages,
    stablePrefix,
    dynamicPayload,
    promptStats: {
      systemChars: stablePrefix.length,
      userChars: dynamicPayload.length,
      requestBodyChars: JSON.stringify(requestBody).length,
    },
  };
}

export function promptMessageForStableBlock(content: string): PromptMessage {
  return {
    role: "system",
    content,
    cacheControl: {
      type: "persistent",
      breakpoint: true,
    },
  };
}
