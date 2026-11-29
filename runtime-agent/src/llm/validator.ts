import { appendFile } from "node:fs/promises";

import type {
  ControlPlaneCommand,
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";

import type { ProposalTask, ReviewTask } from "./types.js";
import { domainStringList } from "./domain-policy.js";
import { validateDomainArtifactBinding } from "./domain-adapters/index.js";

export function collectSnapshotEntityIds(snapshot: RuntimeSnapshot): Set<string> {
  const ids = new Set<string>();
  const addRecordIds = (record: Record<string, unknown>, keys: string[]) => {
    for (const key of keys) {
      const value = record[key];
      if (typeof value === "string" && value.length > 0) {
        ids.add(value);
      }
    }
  };
  for (const platform of snapshot.platforms) {
    addRecordIds(platform, [
      "agentId",
      "agent_id",
      "id",
      "entityId",
      "agentInstId",
      "runtime_agent_id",
    ]);
  }
  for (const target of snapshot.targets) {
    addRecordIds(target, [
      "targetId",
      "target_id",
      "id",
      "entityId",
      "agentInstId",
      "runtime_agent_id",
    ]);
  }
  for (const track of snapshot.tracks) {
    addRecordIds(track, [
      "id",
      "targetId",
      "target_id",
      "entityId",
      "agentInstId",
      "runtime_agent_id",
    ]);
  }
  for (const event of snapshot.recentEvents) {
    addRecordIds(event, [
      "fireSourceId",
      "fire_source_id",
      "targetId",
      "target_id",
      "entityId",
      "agentInstId",
      "runtime_agent_id",
    ]);
    const payload = event.payload && typeof event.payload === "object"
      ? (event.payload as Record<string, unknown>)
      : undefined;
    if (payload) {
      addRecordIds(payload, [
        "fireSourceId",
        "fire_source_id",
        "targetId",
        "target_id",
        "entityId",
        "agentInstId",
        "runtime_agent_id",
      ]);
    }
  }
  return ids;
}

export function getCommandEntityIds(command: ControlPlaneCommand): { agentId?: string; targetId?: string } {
  const payload = command.payload as Record<string, unknown> | undefined;
  const params = payload?.params as Record<string, unknown> | undefined;
  return {
    agentId: typeof payload?.agent_id === "string" ? payload.agent_id : undefined,
    targetId:
      typeof params?.targetId === "string"
        ? params.targetId
        : typeof params?.TargetFireSourceId === "string"
          ? params.TargetFireSourceId
          : typeof payload?.targetId === "string"
            ? payload.targetId
            : typeof payload?.target_id === "string"
              ? payload.target_id
              : undefined,
  };
}

export function logEntityValidation(
  stage: string,
  removedCount: number,
  message: string,
) {
  const envDebug = process.env.RUNTIME_AGENT_LLM_DEBUG_FILE;
  if (!envDebug) return;
  appendFile(
    envDebug,
    `${JSON.stringify({ ts: new Date().toISOString(), stage, removedCount, message })}\n`,
  ).catch(() => {});
}

export function validateProposalAgainstSnapshot(
  proposal: Proposal,
  task: ProposalTask,
): Proposal {
  const validIds = collectSnapshotEntityIds(task.snapshot);
  const domainArtifactTypes = domainValidatedArtifactTypes(task.scenario);
  const filteredCommands: ControlPlaneCommand[] = [];

  for (const command of proposal.commands) {
    const { agentId, targetId } = getCommandEntityIds(command);
    if (agentId && !validIds.has(agentId)) {
      logEntityValidation(
        "validate_proposal",
        1,
        `stripping command ${command.commandId}: agent_id "${agentId}" not found in snapshot entities`,
      );
      continue;
    }
    if (targetId && !validIds.has(targetId)) {
      logEntityValidation(
        "validate_proposal",
        1,
        `stripping command ${command.commandId}: targetId "${targetId}" not found in snapshot entities`,
      );
      continue;
    }
    filteredCommands.push(command);
  }

  const artifactKeys = new Set<string>();
  const filteredArtifacts: Proposal["artifacts"] = [];
  for (const artifact of proposal.artifacts) {
    const type = typeof artifact.type === "string" ? artifact.type : "";
    if (!domainArtifactTypes.has(type)) {
      filteredArtifacts.push(artifact);
      continue;
    }

    const domainValidation = validateDomainArtifactBinding(task, artifact, type);
    if (!domainValidation) {
      filteredArtifacts.push(artifact);
      continue;
    }

    if (!domainValidation.valid) {
      logEntityValidation(
        "validate_proposal",
        1,
        `stripping ${domainValidation.reason ?? `${type} artifact with invalid domain binding`}`,
      );
      continue;
    }

    const key = domainValidation.dedupeKey ?? JSON.stringify(artifact);
    if (artifactKeys.has(key)) {
      logEntityValidation(
        "validate_proposal",
        1,
        `stripping duplicate ${type} artifact for key "${key}"`,
      );
      continue;
    }
    artifactKeys.add(key);
    filteredArtifacts.push(artifact);
  }

  const strippedCommandCount = proposal.commands.length - filteredCommands.length;
  const strippedArtifactCount = proposal.artifacts.length - filteredArtifacts.length;
  if (strippedCommandCount > 0 || strippedArtifactCount > 0) {
    logEntityValidation(
      "validate_proposal",
      strippedCommandCount + strippedArtifactCount,
      `stripped ${strippedCommandCount} command(s) and ${strippedArtifactCount} artifact(s) with invalid or duplicate entity bindings from proposal ${proposal.proposalId}`,
    );
    return {
      ...proposal,
      commands: filteredCommands,
      artifacts: filteredArtifacts,
      rationale: strippedCommandCount + strippedArtifactCount > 0
        ? `${proposal.rationale} [Validated: ${strippedCommandCount} command(s), ${strippedArtifactCount} artifact(s) stripped — invalid or duplicate entity bindings.]`
        : proposal.rationale,
    };
  }

  return proposal;
}

export function domainValidatedArtifactTypes(scenario: LoadedScenario): Set<string> {
  return new Set(domainStringList(scenario, "llm", "entityValidatedArtifacts"));
}

export function validateReviewDecisionAgainstSnapshot(
  review: ReviewDecision,
  task: ProposalTask | ReviewTask,
): ReviewDecision {
  const snapshot =
    "snapshot" in task ? task.snapshot : undefined;
  if (!snapshot) {
    return review;
  }
  const validIds = collectSnapshotEntityIds(snapshot);
  const filteredCommands: ControlPlaneCommand[] = [];

  for (const command of review.approvedCommands) {
    const { agentId, targetId } = getCommandEntityIds(command);
    if (agentId && !validIds.has(agentId)) {
      logEntityValidation(
        "validate_review",
        1,
        `stripping approved command ${command.commandId}: agent_id "${agentId}" not found in snapshot entities`,
      );
      continue;
    }
    if (targetId && !validIds.has(targetId)) {
      logEntityValidation(
        "validate_review",
        1,
        `stripping approved command ${command.commandId}: targetId "${targetId}" not found in snapshot entities`,
      );
      continue;
    }
    filteredCommands.push(command);
  }

  const strippedCount = review.approvedCommands.length - filteredCommands.length;
  if (strippedCount > 0) {
    return {
      ...review,
      approvedCommands: filteredCommands,
      notes: [
        ...review.notes,
        `Validated: ${strippedCount} approved command(s) stripped — referencing entities not in snapshot.`,
      ],
    };
  }

  return review;
}
