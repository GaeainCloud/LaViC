import type { Proposal } from "../schemas/runtime.js";
import {
  summarizeDispatchResult,
  summarizeProposal,
  summarizeReviewDecision,
} from "../llm/summaries.js";
import { isFailedOrRejectedAck } from "./snapshot-reducer.js";

export function compactRuntimeHistory(
  previousTicks: Array<Record<string, unknown>> | undefined,
) {
  const ticks = (previousTicks ?? []).slice(-5);
  const failedCommands: Array<Record<string, unknown>> = [];
  const latestAcceptedCommands: Array<Record<string, unknown>> = [];
  const recentReviewed: Array<Record<string, unknown>> = [];

  for (const tick of ticks) {
    const dispatch = summarizeDispatchResult(tick.dispatchResult);
    const results = Array.isArray(dispatch?.results)
      ? dispatch.results as Array<Record<string, unknown>>
      : [];
    for (const result of results) {
      const statusRecord = {
        tickId: tick.tickId,
        ...result,
      };
      if (isFailedOrRejectedAck(statusRecord)) {
        failedCommands.push(statusRecord);
      } else if (String(result.status ?? "").toLowerCase().includes("accepted") ||
        String(result.status ?? "").toLowerCase().includes("applied") ||
        String(result.status ?? "").toLowerCase().includes("success")) {
        latestAcceptedCommands.push(statusRecord);
      }
    }

    const review = summarizeReviewDecision(tick.reviewDecision);
    if (review) {
      recentReviewed.push({
        tickId: tick.tickId,
        approvedCommands: review.approvedCommands.slice(0, 4),
        notes: review.notes,
      });
    }
  }

  return {
    failedCommands: failedCommands.slice(-8),
    latestAcceptedCommands: latestAcceptedCommands.slice(-8),
    recentReviewed: recentReviewed.slice(-3),
  };
}

export function summarizeUpstreamProposals(proposals: Proposal[] | undefined) {
  return (proposals ?? []).slice(-4).map((proposal) => summarizeProposal(proposal));
}

export function summarizeReviewerProposals(proposals: Proposal[] | undefined) {
  return (proposals ?? []).slice(0, 6).map((proposal) => summarizeProposal(proposal));
}
