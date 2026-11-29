import type { Proposal } from "../../schemas/runtime.js";

import type { LlmTask, ProposalTask } from "../types.js";
import {
  buildAirStrikeDerivedContext,
  buildAirStrikeMissionState,
  buildAirStrikeOutputContractFallback,
  buildAirStrikeRoleGuidanceFallback,
  constrainAirStrikeCommanderProposal,
  isAirStrikeTask,
  resolveAirStrikeFocusAgentId,
  shouldAlignAirStrikeReviewCommands,
} from "./air-strike.js";
import {
  buildForestFireDerivedContext,
  isForestFireTask,
  recoverForestFireProposalFromText,
  validateForestFireArtifactBinding,
} from "./forest-fire.js";
import type {
  DomainArtifactValidationResult,
  DomainDerivedContextBase,
} from "./types.js";

export function buildDomainOutputContractFallback(task: LlmTask): string[] {
  return buildAirStrikeOutputContractFallback(task) ?? [];
}

export function buildDomainRoleGuidanceFallback(task: LlmTask): string[] {
  return buildAirStrikeRoleGuidanceFallback(task) ?? [];
}

export function buildDomainDerivedContext(
  task: LlmTask,
  base: DomainDerivedContextBase,
): Record<string, unknown> | undefined {
  if (isAirStrikeTask(task)) {
    return buildAirStrikeDerivedContext(task, base);
  }
  if (isForestFireTask(task)) {
    return buildForestFireDerivedContext(task, base);
  }
  return undefined;
}

export function resolveDomainFocusAgentId(
  task: LlmTask,
  derivedContext: Record<string, unknown>,
): string | undefined {
  if (isAirStrikeTask(task)) {
    return resolveAirStrikeFocusAgentId(task, derivedContext);
  }
  return undefined;
}

export function buildDomainMissionState(
  task: LlmTask,
  derivedContext: Record<string, unknown>,
  executionResults: Array<Record<string, unknown>>,
): Record<string, unknown> | undefined {
  if (isAirStrikeTask(task)) {
    return buildAirStrikeMissionState(task, derivedContext, executionResults);
  }
  return undefined;
}

export function constrainDomainProposal(
  proposal: Proposal,
  task: ProposalTask,
): Proposal | undefined {
  if (isAirStrikeTask(task)) {
    return constrainAirStrikeCommanderProposal(proposal, task);
  }
  return undefined;
}

export function shouldAlignDomainReviewCommands(task: LlmTask): boolean {
  if (isAirStrikeTask(task)) {
    return shouldAlignAirStrikeReviewCommands(task);
  }
  if (isForestFireTask(task)) {
    return true;
  }
  return false;
}

export function recoverDomainProposalFromText(
  task: ProposalTask,
  content: string,
): Proposal | null {
  if (isForestFireTask(task)) {
    return recoverForestFireProposalFromText(task, content);
  }
  return null;
}

export function validateDomainArtifactBinding(
  task: ProposalTask,
  artifact: Record<string, unknown>,
  type: string,
): DomainArtifactValidationResult | undefined {
  if (isForestFireTask(task)) {
    return validateForestFireArtifactBinding({
      artifact,
      type,
      task,
      snapshot: task.snapshot,
    });
  }
  return undefined;
}
