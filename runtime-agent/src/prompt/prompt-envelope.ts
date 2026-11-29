export type PromptStage = "proposal" | "review" | "todo" | "task_goal";

export type PromptMessage = {
  role: "system" | "user";
  content: string;
  cacheControl?: {
    type: "ephemeral" | "persistent";
    breakpoint?: boolean;
  };
};

export interface PromptEnvelope {
  workspaceId: string;
  recordSig: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  schemaVersion: string;
  cacheKey: string;
  stablePrefixHash: string;
  dynamicPayloadHash: string;
  requestBodyChars: number;
  stablePrefix: PromptMessage[];
  dynamicPayload: unknown;
  outputSchemaHint: string;
}

export type PromptEnvelopeDebugInfo = {
  systemChars: number;
  userChars: number;
  requestBodyChars: number;
};
