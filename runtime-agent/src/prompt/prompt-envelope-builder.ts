import path from "node:path";

import type { LoadedScenario } from "../schemas/runtime.js";
import {
  buildDerivedContext,
  buildOutputContract,
  buildRoleGuidance,
  buildUserPayload,
  compactPromptSections,
  renderPromptSections,
  type PromptSection,
} from "../llm/prompt-builder.js";
import type { LlmTask } from "../llm/types.js";
import { selectRuntimeContext } from "../context/context-selector.js";
import type { RuntimeContextPolicy } from "../context/snapshot-reducer.js";
import {
  deterministicStringify,
  promptFingerprint,
} from "./prompt-fingerprint.js";
import type { PromptEnvelope, PromptStage } from "./prompt-envelope.js";
import {
  promptMessageForStableBlock,
  renderPromptEnvelopeRequestBody,
} from "./prompt-renderer.js";

const PROMPT_SCHEMA_VERSION = "runtime-agent.prompt-envelope.v1";

export function buildPromptEnvelopeForTask(input: {
  task: LlmTask;
  model: string;
  temperature: number;
  schemaVersion?: string;
}): PromptEnvelope {
  const { task } = input;
  const roleGuidance = buildRoleGuidance(task);
  const outputContract = buildOutputContract(task);
  const derivedContext = buildDerivedContext(task);
  const outputSchemaHint = outputSchemaHintForStage(task.kind);
  const dynamicPayload = contextSelectorEnabled(task.scenario)
    ? selectRuntimeContext({
        scenario: task.scenario,
        agent: task.agent,
        stage: task.kind,
        snapshot: task.snapshot,
        tickId: task.tickId,
        previousTicks: task.kind === "proposal" ? task.previousTicks : [],
        upstreamProposals: task.kind === "proposal" ? task.upstreamProposals : [],
        proposals: task.kind === "review" ? task.proposals : [],
        derivedContext,
        policy: task.scenario.runtime.contextPolicy as RuntimeContextPolicy | undefined,
      })
    : buildUserPayload(task, derivedContext);
  const stableSections = stablePromptSections({
    scenario: task.scenario,
    stage: task.kind,
    schemaHint: outputSchemaHint,
    roleGuidance,
    outputContract,
    agentPrompt: task.agent.prompt,
  });

  return buildPromptEnvelope({
    workspaceId: task.scenario.workspacePath,
    recordSig: task.scenario.recordSig,
    agentId: task.agent.agentId,
    stage: task.kind,
    model: input.model,
    schemaVersion: input.schemaVersion ?? PROMPT_SCHEMA_VERSION,
    stableSections,
    dynamicPayload,
    outputSchemaHint,
    temperature: input.temperature,
  });
}

export function buildManualPromptEnvelope(input: {
  workspaceId: string;
  recordSig: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  temperature: number;
  stableSections: PromptSection[];
  dynamicPayload: unknown;
  outputSchemaHint: string;
  schemaVersion?: string;
}): PromptEnvelope {
  return buildPromptEnvelope({
    ...input,
    schemaVersion: input.schemaVersion ?? PROMPT_SCHEMA_VERSION,
  });
}

function buildPromptEnvelope(input: {
  workspaceId: string;
  recordSig: string;
  agentId: string;
  stage: PromptStage;
  model: string;
  schemaVersion: string;
  stableSections: PromptSection[];
  dynamicPayload: unknown;
  outputSchemaHint: string;
  temperature: number;
}): PromptEnvelope {
  const stableBlock = renderPromptSections(compactPromptSections(input.stableSections));
  const stablePrefix = [promptMessageForStableBlock(stableBlock)];
  const stablePrefixHash = promptFingerprint(stablePrefix);
  const dynamicPayloadHash = promptFingerprint(input.dynamicPayload);
  const cacheKey = [
    input.workspaceId || input.recordSig,
    input.recordSig,
    input.agentId,
    input.stage,
    input.model,
    input.schemaVersion,
    stablePrefixHash,
  ].map(cacheKeyPart).join(":");
  const envelope: PromptEnvelope = {
    workspaceId: input.workspaceId,
    recordSig: input.recordSig,
    agentId: input.agentId,
    stage: input.stage,
    model: input.model,
    schemaVersion: input.schemaVersion,
    cacheKey,
    stablePrefixHash,
    dynamicPayloadHash,
    requestBodyChars: 0,
    stablePrefix,
    dynamicPayload: input.dynamicPayload,
    outputSchemaHint: input.outputSchemaHint,
  };
  return {
    ...envelope,
    requestBodyChars: JSON.stringify(renderPromptEnvelopeRequestBody(envelope, {
      temperature: input.temperature,
      responseFormat: { type: "json_object" },
    })).length,
  };
}

function stablePromptSections(input: {
  scenario: LoadedScenario;
  stage: PromptStage;
  schemaHint: string;
  roleGuidance: string[];
  outputContract: string[];
  agentPrompt: string;
}): PromptSection[] {
  return [
    {
      title: "系统",
      content: [
        "你是多Agent仿真决策运行时中的子Agent。",
        "只返回JSON。",
        "不要输出markdown代码块标记（```）。",
        "不要在JSON前后输出解释文字。",
        "不要输出<think>块。",
        "不要编造字段名，使用已知的精确字段名。",
        "缺失字段视为不可用；用户载荷已刻意精简。",
        "关键规则：所有实体ID（agent_id, targetId等）必须来自用户载荷的'state'部分。禁止编造、猜测或使用示例ID。如果state中不存在实体，返回空的actions和commands数组。",
      ].join("\n"),
    },
    {
      title: "Schema",
      content: input.schemaHint,
    },
    {
      title: "角色指引",
      content: input.roleGuidance.join("\n") || "严格遵循agent提示词。",
    },
    {
      title: "输出契约",
      content: input.outputContract.join("\n"),
    },
    ...sharedContextSections(input.scenario),
    {
      title: "Agent指令",
      content: input.agentPrompt,
    },
    {
      title: "运行规则",
      content: input.scenario.rules.agents,
    },
  ];
}

function sharedContextSections(scenario: LoadedScenario): PromptSection[] {
  if (!scenarioContextIndexEnabled(scenario) || scenarioContextIndexLegacyCompat(scenario)) {
    return [];
  }
  const stableRules = scenario.contextIndex?.stableRules;
  if (!stableRules) {
    return [];
  }
  const sections: Array<[string, string | undefined]> = [
    ["共享上下文: Soul", stableRules.soul?.content],
    ["共享上下文: User", stableRules.user?.content],
    ["共享上下文: Scenario", stableRules.scenario?.content],
    ["共享上下文: Tools", stableRules.tools?.content],
    ["共享上下文: Memory", stableRules.memory?.content],
  ];
  return sections.flatMap(([title, content]) =>
    content?.trim()
      ? [{ title, content }]
      : [],
  );
}

export function outputSchemaHintForStage(stage: PromptStage): string {
  if (stage === "proposal") {
    return "返回匹配Proposal的JSON：{proposalId, agentId, tickId, type, confidence, rationale, actions, commands, artifacts, consumes}。";
  }
  if (stage === "review") {
    return "返回匹配ReviewDecision的JSON：{tickId, approvedActions, approvedCommands, rejectedActions, notes}。";
  }
  if (stage === "todo") {
    return "返回匹配Todo规划提示要求的JSON。init阶段返回{todos}，cycle阶段返回{ops}。";
  }
  return "返回匹配TaskGoal AgentLoop要求的JSON：{patches, notes}。";
}

function contextSelectorEnabled(scenario: LoadedScenario): boolean {
  const env = process.env.RUNTIME_AGENT_CONTEXT_SELECTOR_ENABLED;
  if (env !== undefined) {
    return env === "1" || env.toLowerCase() === "true";
  }
  return scenario.runtime.contextPolicy?.enabled === true;
}

function scenarioContextIndexEnabled(scenario: LoadedScenario): boolean {
  const env = process.env.RUNTIME_AGENT_CONTEXT_INDEX_ENABLED;
  if (env !== undefined) {
    return env === "1" || env.toLowerCase() === "true";
  }
  return scenario.runtime.scenarioContextIndex?.enabled === true;
}

function scenarioContextIndexLegacyCompat(scenario: LoadedScenario): boolean {
  const env = process.env.RUNTIME_AGENT_CONTEXT_INDEX_LEGACY_AGENT_PROMPT_COMPAT;
  if (env !== undefined) {
    return env === "1" || env.toLowerCase() === "true";
  }
  return scenario.runtime.scenarioContextIndex?.legacyAgentPromptCompat === true;
}

function cacheKeyPart(value: string): string {
  const normalized = value || "none";
  if (normalized.length < 48 && /^[A-Za-z0-9_.-]+$/.test(normalized)) {
    return normalized;
  }
  return promptFingerprint({
    value: normalized,
    basename: path.basename(normalized),
  }).slice(0, 16);
}

export function envelopeDebugMetadata(envelope: PromptEnvelope) {
  return {
    cacheKey: envelope.cacheKey,
    stablePrefixHash: envelope.stablePrefixHash,
    dynamicPayloadHash: envelope.dynamicPayloadHash,
    requestBodyChars: envelope.requestBodyChars,
    dynamicPayloadPreviewHash: promptFingerprint(deterministicStringify(envelope.dynamicPayload).slice(0, 1000)),
  };
}
