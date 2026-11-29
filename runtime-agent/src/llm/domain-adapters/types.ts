import type { Proposal, RuntimeSnapshot } from "../../schemas/runtime.js";

import type { ProposalTask } from "../types.js";

export type DomainDerivedContextBase = {
  eventTypes: string[];
  upstreamArtifacts: Array<Record<string, unknown>>;
};

export type DomainArtifactValidationInput = {
  artifact: Record<string, unknown>;
  type: string;
  task: ProposalTask;
  snapshot: RuntimeSnapshot;
};

export type DomainArtifactValidationResult = {
  valid: boolean;
  reason?: string;
  dedupeKey?: string;
};

export type DomainRecoveredProposal = Proposal | null;
