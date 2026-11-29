import type { Proposal, ReviewDecision } from "../schemas/runtime.js";

import type { ProposalTask, ReviewTask } from "./types.js";
import { recoverDomainProposalFromText } from "./domain-adapters/index.js";

export function recoverProposalFromText(task: ProposalTask, content: string): Proposal | null {
  return recoverDomainProposalFromText(task, content);
}

export function recoverReviewFromText(task: ReviewTask, content: string): ReviewDecision | null {
  if (/approve|approved|批准|通过/i.test(content)) {
    return {
      tickId: task.tickId,
      approvedActions: task.proposals.flatMap((proposal) => proposal.actions),
      approvedCommands: task.proposals.flatMap((proposal) => proposal.commands),
      rejectedActions: [],
      notes: ["Recovered review approval from non-strict LLM output."],
    };
  }
  if (/reject|rejected|拒绝/i.test(content)) {
    return {
      tickId: task.tickId,
      approvedActions: [],
      approvedCommands: [],
      rejectedActions: [],
      notes: ["Recovered review rejection from non-strict LLM output."],
    };
  }
  return null;
}
