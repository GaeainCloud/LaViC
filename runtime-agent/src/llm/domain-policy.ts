import type { LoadedScenario, Proposal, ReviewDecision } from "../schemas/runtime.js";
import {
  domainSection,
  stringArray,
} from "../runtime/domain-config.js";

import { asRecord } from "./shared.js";

export function domainRejectedCommandActions(scenario: LoadedScenario): Set<string> {
  return new Set(domainStringList(scenario, "llm", "rejectedCommandActions"));
}

export function domainStringList(
  scenario: LoadedScenario,
  section: string,
  key: string,
): string[] {
  const config = domainSection(scenario, section);
  return stringArray(config[key]);
}

export function filterDomainRejectedCommandActions(
  review: ReviewDecision,
  scenario: LoadedScenario,
): ReviewDecision {
  const rejectedActions = domainRejectedCommandActions(scenario);
  if (rejectedActions.size === 0) {
    return review;
  }
  const approvedCommands = review.approvedCommands.filter((command) => {
    if (command.name !== "world.entity.command.action") return true;
    const payload = asRecord(command.payload) ?? {};
    const action = typeof payload.action === "string" ? payload.action : "";
    return !rejectedActions.has(action);
  });
  if (approvedCommands.length === review.approvedCommands.length) {
    return review;
  }
  return {
    ...review,
    approvedCommands,
    notes: [
      ...review.notes,
      `Validated: stripped ${review.approvedCommands.length - approvedCommands.length} configured rejected command action(s).`,
    ],
  };
}

export function constrainDomainRejectedCommandActions(
  proposal: Proposal,
  scenario: LoadedScenario,
): Proposal {
  const rejectedActions = domainRejectedCommandActions(scenario);
  if (rejectedActions.size === 0) {
    return proposal;
  }
  const filteredCommands = proposal.commands.filter((command) => {
    if (command.name !== "world.entity.command.action") return true;
    const payload = asRecord(command.payload) ?? {};
    const action = typeof payload.action === "string" ? payload.action : "";
    return !rejectedActions.has(action);
  });
  if (filteredCommands.length === proposal.commands.length) {
    return proposal;
  }
  const strippedCount = proposal.commands.length - filteredCommands.length;
  return {
    ...proposal,
    commands: filteredCommands,
    rationale: `${proposal.rationale} [Validated: stripped ${strippedCount} configured rejected command action(s).]`,
    artifacts: proposal.artifacts,
  };
}
