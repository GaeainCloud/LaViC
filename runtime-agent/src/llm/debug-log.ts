import { appendFile } from "node:fs/promises";

import type { LlmTask } from "./types.js";

export const DEFAULT_LLM_DEBUG_FILE = "/tmp/runtime-agent.llm-debug.ndjson";

export function resolveLlmDebugFilePath(): string {
  return process.env.RUNTIME_AGENT_LLM_DEBUG_FILE || DEFAULT_LLM_DEBUG_FILE;
}

export type LlmDebugStage =
  | "request"
  | "request_full"
  | "response_full"
  | "raw"
  | "http_body"
  | "http_body_error"
  | "parse_completed"
  | "parse_error"
  | "normalize_completed"
  | "normalized"
  | "recovered"
  | "error"
  | "slow_start"
  | "slow_completed"
  | "slow_timeout"
  | "slow_error"
  | "slow_detached_error"
  | "todo_init_prompt"
  | "todo_cycle_prompt"
  | "agent_start"
  | "agent_complete"
  | "agent_error"
  | "http_start"
  | "http_response"
  | "http_error"
  | "http_timeout"
  | "http_aborted";

export async function writeLlmDebugEntry(entry: Record<string, unknown>) {
  const filePath = resolveLlmDebugFilePath();
  if (!filePath) {
    return;
  }
  await appendFile(
    filePath,
    `${JSON.stringify({
      ts: new Date().toISOString(),
      ...entry,
    })}\n`,
  );
}

export async function writeProviderDebugLog(input: {
  stage: LlmDebugStage;
  roundId: string;
  task: LlmTask;
  model?: string;
  payload: Record<string, unknown> | string;
}) {
  await writeLlmDebugEntry({
    traceId: input.task.traceId,
    roundId: input.roundId,
    stage: input.stage,
    kind: input.task.kind,
    recordSig: input.task.scenario.recordSig,
    agentId: input.task.agent.agentId,
    role: input.task.agent.role,
    model: input.model ?? "unknown",
    tickId: input.task.tickId,
    payload: input.payload,
  });
}
