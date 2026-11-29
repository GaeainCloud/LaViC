import type {
  ControlPlaneCommand,
  LoadedScenario,
  PrimitiveAction,
  Proposal,
  RuntimeSnapshot,
} from "../schemas/runtime.js";

import {
  summarizeLocation,
  summarizeParams,
  truncateText,
} from "./shared.js";

export function summarizeCommand(
  command: Pick<ControlPlaneCommand, "commandId" | "name" | "payload">,
) {
  const summary: Record<string, unknown> = {
    name: command.name,
  };
  if (command.commandId) {
    summary.commandId = command.commandId;
  }

  const payload = command.payload;
  if (payload && typeof payload === "object") {
    const objectPayload = payload as Record<string, unknown>;
    const compactPayload: Record<string, unknown> = {};
    for (const key of ["agent_id", "action", "targetId"]) {
      const value = objectPayload[key];
      if (typeof value === "string" && value.length > 0) {
        compactPayload[key] = value;
      }
    }
    const params = summarizeParams(objectPayload.params);
    if (params) {
      compactPayload.params = params;
    }
    if (Object.keys(compactPayload).length > 0) {
      summary.payload = compactPayload;
    }
  }

  return summary;
}

export function summarizeAction(action: PrimitiveAction) {
  return {
    commandId: action.commandId,
    type: action.type,
    agentId: action.agentId,
    targetId: action.targetId,
    params: summarizeParams(action.params),
  };
}

export function summarizeArtifact(artifact: Record<string, unknown>) {
  const summary: Record<string, unknown> = {};
  for (const key of [
    "type",
    "targetId",
    "fireSourceId",
    "aircraftId",
    "agentId",
    "source",
  ]) {
    const value = artifact[key];
    if (typeof value === "string" && value.length > 0) {
      summary[key] = value;
    }
  }
  if (!summary.type) {
    summary.type =
      typeof artifact.type === "string" && artifact.type.length > 0
        ? artifact.type
        : "artifact";
  }
  return summary;
}

export function summarizeContact(record: Record<string, unknown>) {
  const summary: Record<string, unknown> = {};
  for (const key of [
    "trackId",
    "targetId",
    "sourceAgentId",
    "agentId",
    "distance",
    "lon",
    "lat",
    "height",
  ]) {
    const value = record[key];
    if (
      typeof value === "string" ||
      (typeof value === "number" && Number.isFinite(value))
    ) {
      summary[key] = value;
    }
  }
  return summary;
}

export function summarizePlatform(record: Record<string, unknown>) {
  const summary: Record<string, unknown> = {};
  for (const key of [
    "agentId",
    "id",
    "status",
    "role",
    "group",
    "team",
    "label",
    "name",
    "displayName",
    "agentName",
    "iffcode",
    "parentAgentId",
    "asmParentPath",
    "waypointKeyword",
  ]) {
    const value = record[key];
    if (typeof value === "string" && value.length > 0) {
      summary[key] = value;
    }
  }

  for (const key of ["childCount", "azimuth", "speed", "ncycles"]) {
    const value = record[key];
    if (typeof value === "number" && Number.isFinite(value)) {
      summary[key] = value;
    }
  }

  const position = summarizeLocation(record.position);
  if (position) {
    summary.position = position;
  }

  return summary;
}

export function parseCompactEventSummary(summary: string): Record<string, unknown> | string {
  try {
    const parsed = JSON.parse(summary) as Record<string, unknown>;
    const compact: Record<string, unknown> = {};
    for (const key of ["distance", "lon", "lat", "hgt", "height", "status"]) {
      const value = parsed[key];
      if (
        typeof value === "string" ||
        (typeof value === "number" && Number.isFinite(value)) ||
        typeof value === "boolean"
      ) {
        compact[key] = value;
      }
    }
    return Object.keys(compact).length > 0 ? compact : truncateText(summary, 80);
  } catch {
    return truncateText(summary, 80);
  }
}

export function summarizeEvent(record: Record<string, unknown>) {
  const eventType = String(
    record.eventType ?? record.type ?? record.kind ?? "unknown",
  );
  const summary: Record<string, unknown> = {
    eventType,
  };
  for (const key of ["eventId", "sourceAgentId", "targetId", "simTime"]) {
    const value = record[key];
    if (
      typeof value === "string" ||
      (typeof value === "number" && Number.isFinite(value))
    ) {
      summary[key] = value;
    }
  }
  if (typeof record.summary === "string" && eventType !== "event_summary") {
    summary.summary = parseCompactEventSummary(record.summary);
  }
  return summary;
}

export function summarizeCommandAck(record: Record<string, unknown>) {
  const summary: Record<string, unknown> = {};
  for (const key of ["commandId", "status", "handledBy", "timestamp", "action", "agentId", "targetId"]) {
    const value = record[key];
    if (
      typeof value === "string" ||
      (typeof value === "number" && Number.isFinite(value))
    ) {
      summary[key] = value;
    }
  }
  if (typeof record.result === "object" && record.result) {
    const result = record.result as Record<string, unknown>;
    for (const key of ["hit", "destroyed", "damage", "outcome"]) {
      const value = result[key];
      if (typeof value === "string" || typeof value === "number" || typeof value === "boolean") {
        summary[key] = value;
      }
    }
  }
  return summary;
}

export function summarizeSnapshot(snapshot: RuntimeSnapshot, focusAgentId?: string) {
  const recentCommandAcks = snapshot.commandAcks
    .filter((ack) => {
      const timestamp =
        typeof ack.timestamp === "string" ? Date.parse(ack.timestamp) : Number.NaN;
      if (!Number.isFinite(timestamp)) {
        return true; // include acks without timestamps (may be streaming acks)
      }
      return Date.now() - timestamp <= 120_000;
    })
    .slice(-8)
    .map((ack) => summarizeCommandAck(ack));
  const summarizedTracks = snapshot.tracks.map((track) => summarizeContact(track));
  const observedTracks = focusAgentId
    ? summarizedTracks.filter((track) => track.sourceAgentId === focusAgentId)
    : [];
  const focusedTracks = focusAgentId
    ? observedTracks.length > 0
      ? observedTracks
      : summarizedTracks.filter((track) =>
        [track.sourceAgentId, track.targetId, track.agentId].includes(focusAgentId),
        )
    : [];
  const tracks = (focusedTracks.length > 0 ? focusedTracks : summarizedTracks).slice(0, 4);

  const relevantAgentIds = new Set<string>();
  if (focusAgentId) {
    relevantAgentIds.add(focusAgentId);
  }
  for (const entry of tracks) {
    for (const key of ["sourceAgentId", "targetId", "agentId"] as const) {
      const value = entry[key];
      if (typeof value === "string" && value.length > 0) {
        relevantAgentIds.add(value);
      }
    }
  }

  const summarizedTargets = snapshot.targets.map((target) => summarizeContact(target));
  const observedTargets = focusAgentId
    ? summarizedTargets.filter((target) => target.sourceAgentId === focusAgentId)
    : [];
  const focusedTargets = Array.from(relevantAgentIds).length > 0
    ? (observedTargets.length > 0 ? observedTargets : summarizedTargets).filter((target) =>
        [target.sourceAgentId, target.targetId, target.agentId].some((value) =>
          typeof value === "string" && relevantAgentIds.has(value),
        ),
      )
    : [];
  const targets = (focusedTargets.length > 0 ? focusedTargets : summarizedTargets).slice(0, 4);

  for (const entry of targets) {
    for (const key of ["sourceAgentId", "targetId", "agentId"] as const) {
      const value = entry[key];
      if (typeof value === "string" && value.length > 0) {
        relevantAgentIds.add(value);
      }
    }
  }

  const summarizedPlatforms = snapshot.platforms.map((platform) =>
    summarizePlatform(platform),
  );
  const focusedPlatforms = Array.from(relevantAgentIds).length > 0
    ? summarizedPlatforms.filter((platform) => {
        const platformId =
          typeof platform.agentId === "string"
            ? platform.agentId
            : typeof platform.id === "string"
              ? platform.id
              : undefined;
        return Boolean(platformId && relevantAgentIds.has(platformId));
      })
    : [];
  const platforms = (focusedPlatforms.length > 0 ? focusedPlatforms : summarizedPlatforms).slice(
    0,
    6,
  );

  const interestingEvents = snapshot.recentEvents
    .filter((event) => {
      const eventType = String(event.eventType ?? event.type ?? event.kind ?? "");
      return (
        eventType.length > 0 &&
        eventType !== "event_summary" &&
        eventType !== "command_ack"
      );
    })
    .map((event) => summarizeEvent(event));
  const observedEvents = focusAgentId
    ? interestingEvents.filter((event) => event.sourceAgentId === focusAgentId)
    : [];
  const focusedEvents = focusAgentId
    ? (observedEvents.length > 0 ? observedEvents : interestingEvents).filter((event) =>
        [event.sourceAgentId, event.targetId].includes(focusAgentId),
        )
    : [];
  const events = (focusedEvents.length > 0 ? focusedEvents : interestingEvents)
    .slice(-4);

  const resourceState = snapshot.resourceState
    .map((item) => {
      const summary: Record<string, unknown> = {};
      for (const key of ["agentId", "source", "status", "sensingInfoCount"]) {
        const value = item[key];
        if (
          typeof value === "string" ||
          (typeof value === "number" && Number.isFinite(value))
        ) {
          summary[key] = value;
        }
      }
      return summary;
    })
    .filter((item) => {
      if (!focusAgentId) {
        return true;
      }
      const agentId = item.agentId;
      return typeof agentId === "string" && relevantAgentIds.has(agentId);
    })
    .slice(0, 4);

  return {
    runtime: {
      recordSig: snapshot.recordSig,
      snapshotRef: snapshot.snapshotRef,
      simTime: snapshot.simTime,
      stepFreq: snapshot.stepFreq,
      health: {
        gaeactor: snapshot.health.gaeactor,
      },
    },
    counts: {
      platforms: snapshot.platforms.length,
      tracks: snapshot.tracks.length,
      targets: snapshot.targets.length,
      formations: snapshot.formations.length,
      resourceState: snapshot.resourceState.length,
      recentEvents: snapshot.recentEvents.length,
      commandAcks: recentCommandAcks.length,
    },
    platforms,
    tracks,
    targets,
    events,
    commandAcks: recentCommandAcks,
    resourceState,
  };
}

export function summarizeProposal(proposal: Proposal) {
  const flightCommands = new Map<string, Record<string, unknown>>();
  const otherCommands: Array<Record<string, unknown>> = [];
  for (const command of proposal.commands.slice(0, 8)) {
    const summary = summarizeCommand(command);
    const payload =
      summary.payload && typeof summary.payload === "object"
        ? (summary.payload as Record<string, unknown>)
        : undefined;
    const action = typeof payload?.action === "string" ? payload.action : undefined;
    const agentId = typeof payload?.agent_id === "string" ? payload.agent_id : undefined;
    const params =
      payload?.params && typeof payload.params === "object"
        ? (payload.params as Record<string, unknown>)
        : undefined;
    if (
      agentId &&
      action &&
      ["Heading", "Height", "Speed"].includes(action)
    ) {
      const current = flightCommands.get(agentId) ?? {
        name: "world.entity.command.action",
        payload: {
          agent_id: agentId,
          action: "flying",
          params: {},
        },
      };
      const currentPayload = current.payload as Record<string, unknown>;
      const currentParams =
        currentPayload.params && typeof currentPayload.params === "object"
          ? (currentPayload.params as Record<string, unknown>)
          : {};
      if (action === "Heading" && params?.heading !== undefined) {
        currentParams.heading = params.heading;
      }
      if (action === "Height" && params?.height !== undefined) {
        currentParams.height = params.height;
      }
      if (action === "Speed" && params?.speed !== undefined) {
        currentParams.speed = params.speed;
      }
      currentPayload.params = currentParams;
      current.payload = currentPayload;
      flightCommands.set(agentId, current);
      continue;
    }
    otherCommands.push(summary);
  }

  return {
    proposalId: proposal.proposalId,
    agentId: proposal.agentId,
    tickId: proposal.tickId,
    rationale: truncateText(proposal.rationale, 200),
    consumes: proposal.consumes,
    actions: proposal.actions.slice(0, 6).map((action) => summarizeAction(action)),
    commands: [...flightCommands.values(), ...otherCommands].slice(0, 6),
    artifacts: proposal.artifacts.slice(0, 6).map((artifact) =>
      summarizeArtifact(artifact),
    ),
  };
}

export function summarizeReviewDecision(reviewDecision: unknown) {
  if (!reviewDecision || typeof reviewDecision !== "object") {
    return undefined;
  }
  const decision = reviewDecision as Record<string, unknown>;
  const approvedCommands = Array.isArray(decision.approvedCommands)
    ? decision.approvedCommands
        .slice(0, 8)
        .filter(
          (command): command is ControlPlaneCommand =>
            Boolean(command && typeof command === "object"),
        )
        .map((command) => summarizeCommand(command))
    : [];
  const notes = Array.isArray(decision.notes)
    ? decision.notes
        .filter((note): note is string => typeof note === "string")
        .slice(0, 4)
        .map((note) => truncateText(note, 140))
    : [];
  return {
    approvedCommands,
    notes,
  };
}

export function summarizeDispatchResult(dispatchResult: unknown) {
  if (!dispatchResult || typeof dispatchResult !== "object") {
    return undefined;
  }
  const dispatch = dispatchResult as Record<string, unknown>;
  const results = Array.isArray(dispatch.results)
    ? dispatch.results
        .slice(0, 8)
        .filter(
          (result): result is Record<string, unknown> =>
            Boolean(result && typeof result === "object"),
        )
        .map((result) => {
          const summary: Record<string, unknown> = {};
          for (const key of ["commandId", "status", "handledBy"]) {
            const value = result[key];
            if (typeof value === "string" && value.length > 0) {
              summary[key] = value;
            }
          }
          return summary;
        })
    : [];

  return {
    results,
  };
}

export function summarizePreviousTicks(previousTicks: Array<Record<string, unknown>>) {
  return previousTicks.slice(-5).map((tick) => {
    const tickId =
      typeof tick.tickId === "number" && Number.isFinite(tick.tickId)
        ? tick.tickId
        : undefined;
    const simTime =
      typeof tick.snapshot === "object" && tick.snapshot
        ? (tick.snapshot as Record<string, unknown>).simTime as number | undefined
        : undefined;
    const proposals = Array.isArray(tick.proposals)
      ? (tick.proposals as Proposal[]).slice(0, 3).map((proposal) => ({
          agentId: proposal.agentId,
          consumes: proposal.consumes.slice(0, 3),
          rationale: truncateText(proposal.rationale, 200),
          commands: proposal.commands.slice(0, 6).map((command) => summarizeCommand(command)),
          actions: proposal.actions.slice(0, 4).map((action) => summarizeAction(action)),
          artifacts: proposal.artifacts.slice(0, 3).map((artifact) =>
            summarizeArtifact(artifact),
          ),
        }))
      : [];
    const review = summarizeReviewDecision(tick.reviewDecision);
    const dispatch = summarizeDispatchResult(tick.dispatchResult);
    return {
      tickId,
      simTime,
      proposals,
      review: review
        ? {
            approvedCount: review.approvedCommands.length,
            notes: review.notes,
          }
        : undefined,
      dispatch,
    };
  });
}

export function summarizeCommandExecutionResults(previousTicks: Array<Record<string, unknown>>) {
  const results: Array<Record<string, unknown>> = [];
  for (const tick of previousTicks.slice(-5)) {
    const dispatchResult = tick.dispatchResult as Record<string, unknown> | undefined;
    const dispatchResults = Array.isArray(dispatchResult?.results)
      ? dispatchResult?.results as Array<Record<string, unknown>>
      : [];
    for (const result of dispatchResults) {
      const commandId = typeof result.commandId === "string" ? result.commandId : undefined;
      const status = typeof result.status === "string" ? result.status : undefined;
      if (!commandId || !status) {
        continue;
      }
      const proposalCommands = Array.isArray(tick.proposals)
        ? (tick.proposals as Proposal[]).flatMap((p) => p.commands)
        : [];
      const matchedCommand = proposalCommands.find((c) => c.commandId === commandId);
      results.push({
        tickId: tick.tickId,
        commandId,
        status,
        handledBy: typeof result.handledBy === "string" ? result.handledBy : undefined,
        name: matchedCommand?.name,
        action: matchedCommand?.payload && typeof matchedCommand.payload === "object"
          ? (matchedCommand.payload as Record<string, unknown>).action
          : undefined,
        agentId: matchedCommand?.payload && typeof matchedCommand.payload === "object"
          ? (matchedCommand.payload as Record<string, unknown>).agent_id
          : undefined,
        targetId: matchedCommand?.payload && typeof matchedCommand.payload === "object"
          ? ((matchedCommand.payload as Record<string, unknown>).params as Record<string, unknown>)?.targetId
          : undefined,
      });
    }
  }
  return results.slice(-10);
}

export function summarizeActivePlan(scenario: LoadedScenario) {
  const plans = scenario.plans ?? [];
  if (plans.length === 0) return undefined;
  return plans.slice(0, 2).map((plan) => ({
    name: plan.name,
    sourcePath: plan.sourcePath,
    data: plan.data,
    body: truncateText(plan.body, 2000),
  }));
}
