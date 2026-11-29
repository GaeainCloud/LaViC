import {
  configuredAgentLines,
} from "../runtime/domain-config.js";

import type { LlmTask } from "./types.js";
import {
  buildDomainDerivedContext,
  buildDomainMissionState,
  buildDomainOutputContractFallback,
  buildDomainRoleGuidanceFallback,
  resolveDomainFocusAgentId,
} from "./domain-adapters/index.js";
import {
  summarizeActivePlan,
  summarizeArtifact,
  summarizeCommandExecutionResults,
  summarizePreviousTicks,
  summarizeProposal,
  summarizeSnapshot,
} from "./summaries.js";
import {
  isCompletedExecutionStatus,
  isFailedExecutionStatus,
} from "./shared.js";

export function buildOutputContract(task: LlmTask): string[] {
  const configured = configuredAgentLines({
    scenario: task.scenario,
    agent: task.agent,
    section: "llm",
    key: task.kind === "proposal" ? "outputContracts" : "reviewContracts",
  });
  if (configured.length > 0) {
    return configured;
  }

  const domainFallback = buildDomainOutputContractFallback(task);
  if (domainFallback.length > 0) {
    return domainFallback;
  }

  if (task.kind === "proposal") {
    return ['只返回一个Proposal JSON对象，字段名保持稳定。'];
  }

  return [
    '只返回一个ReviewDecision JSON对象。',
    'notes必须是字符串数组。',
    '不要在JSON之外输出叙述文字。',
  ];
}

export function buildRoleGuidance(task: LlmTask): string[] {
  const configured = configuredAgentLines({
    scenario: task.scenario,
    agent: task.agent,
    section: "llm",
    key: "roleGuidance",
  });
  if (configured.length > 0) {
    return configured;
  }
  return buildDomainRoleGuidanceFallback(task);
}

export function buildDerivedContext(task: LlmTask) {
  const interestingEventTypes = Array.from(
    new Set(
      task.snapshot.recentEvents
        .map((event) => String(event.eventType ?? event.type ?? event.kind ?? "unknown"))
        .filter((eventType) => eventType !== "event_summary"),
    ),
  ).slice(0, 8);
  const upstreamArtifacts =
    task.kind === "proposal"
      ? task.upstreamProposals.flatMap((proposal) =>
          proposal.artifacts.map((artifact) => ({
            from: proposal.agentId,
            type: artifact.type ?? "artifact",
            artifact: summarizeArtifact(artifact),
          })),
        ).slice(0, 8)
      : task.proposals.flatMap((proposal) =>
          proposal.artifacts.map((artifact) => ({
            from: proposal.agentId,
            type: artifact.type ?? "artifact",
            artifact: summarizeArtifact(artifact),
          })),
        ).slice(0, 8);
  const genericContext = {
    eventTypes: interestingEventTypes,
    upstreamArtifacts,
  };
  return buildDomainDerivedContext(task, genericContext) ?? genericContext;
}

export type PromptSection = {
  title: string;
  content: string;
};

export function normalizePromptContent(content: string): string {
  return content
    .replace(/\r\n/g, "\n")
    .replace(/^([ \t]*#+[ \t]+[^\n]+)\n\1\n+/gm, "$1\n")
    .replace(/\n{3,}/g, "\n\n")
    .trim();
}

export function compactPromptSections(sections: PromptSection[]): PromptSection[] {
  const seen = new Set<string>();
  const result: PromptSection[] = [];
  for (const section of sections) {
    const content = normalizePromptContent(section.content);
    if (!content) {
      continue;
    }
    const dedupeKey = `${section.title}\n${content}`;
    if (seen.has(dedupeKey)) {
      continue;
    }
    seen.add(dedupeKey);
    result.push({
      title: section.title,
      content,
    });
  }
  return result;
}

export function renderPromptSections(sections: PromptSection[]): string {
  return sections.map((section) => `${section.title}:\n${section.content}`).join("\n\n");
}

export function buildUserPayload(task: LlmTask, derivedContext: ReturnType<typeof buildDerivedContext>) {
  const focusAgentId =
    resolveDomainFocusAgentId(task, derivedContext as Record<string, unknown>) ??
    task.agent.agentId;

  const previousTicks =
    task.kind === "proposal" ? task.previousTicks : [];
  const snapshotCommandResults = task.snapshot.commandAcks.flatMap((ack) => {
    const params =
      ack.params && typeof ack.params === "object"
        ? (ack.params as Record<string, unknown>)
        : {};
    return typeof ack.commandId === "string"
      ? [
          {
            tickId: task.tickId,
            commandId: ack.commandId,
            status: typeof ack.status === "string" ? ack.status : undefined,
            handledBy:
              typeof ack.handledBy === "string" ? ack.handledBy : undefined,
            action: typeof ack.action === "string" ? ack.action : undefined,
            agentId:
              typeof ack.agentId === "string"
                ? ack.agentId
                : typeof ack.agent_id === "string"
                  ? ack.agent_id
                  : undefined,
            targetId:
              typeof ack.targetId === "string"
                ? ack.targetId
                : typeof params.targetId === "string"
                  ? params.targetId
                  : undefined,
          },
        ]
      : [];
  });
  const executionResults = [
    ...summarizeCommandExecutionResults(previousTicks),
    ...snapshotCommandResults,
  ];

  const reviewerSyntheticResults = task.kind === "review"
    ? task.proposals.flatMap((proposal) =>
        proposal.commands.map((command) => {
          const payload =
            command.payload && typeof command.payload === "object"
              ? (command.payload as Record<string, unknown>)
              : {};
          const params =
            payload.params && typeof payload.params === "object"
              ? (payload.params as Record<string, unknown>)
              : {};
          return {
            tickId: task.tickId,
            commandId: command.commandId,
            status: "proposed",
            name: command.name,
            action: typeof payload.action === "string" ? payload.action : undefined,
            agentId: typeof payload.agent_id === "string" ? payload.agent_id : undefined,
            targetId: typeof params.targetId === "string" ? params.targetId : undefined,
          };
        }),
      )
    : [];

  const effectiveExecutionResults =
    task.kind === "review"
      ? [...executionResults, ...reviewerSyntheticResults]
      : executionResults;

  const missionState = buildDomainMissionState(
    task,
    derivedContext as Record<string, unknown>,
    effectiveExecutionResults,
  ) ?? {};

  const base = {
    tickId: task.tickId,
    agent: {
      agentId: task.agent.agentId,
      role: task.agent.role,
      kind: task.agent.kind,
    },
    state: summarizeSnapshot(task.snapshot, focusAgentId),
    derivedContext,
    activePlan: summarizeActivePlan(task.scenario),
    executionFeedback: effectiveExecutionResults.length > 0
      ? {
          lastCommandResults: effectiveExecutionResults,
          summary: (() => {
            const accepted = effectiveExecutionResults.filter((r) =>
              isCompletedExecutionStatus(r.status),
            ).length;
            const rejected = effectiveExecutionResults.filter((r) =>
              isFailedExecutionStatus(r.status),
            ).length;
            const pending = effectiveExecutionResults.filter(
              (r) =>
                !isCompletedExecutionStatus(r.status) &&
                !isFailedExecutionStatus(r.status),
            ).length;
            return { total: effectiveExecutionResults.length, accepted, rejected, pending };
          })(),
        }
      : undefined,
    missionState: Object.keys(missionState).length > 0 ? missionState : undefined,
  };

  if (task.kind === "proposal") {
    return {
      ...base,
      history: summarizePreviousTicks(task.previousTicks),
      upstream: task.upstreamProposals.slice(-4).map((proposal) =>
        summarizeProposal(proposal),
      ),
    };
  }

  return {
    ...base,
    proposals: task.proposals.slice(0, 6).map((proposal) => summarizeProposal(proposal)),
  };
}
