import type {
  BatchDispatchResponse,
  ControlPlaneCommand,
  LoadedScenario,
  Proposal,
  ReviewDecision,
  RuntimeSnapshot,
} from "../schemas/runtime.js";

type PreviousTick = {
  tickId?: number;
  proposals?: unknown;
  dispatchResult?: unknown;
};

type ExecutionRecord = {
  commandId: string;
  status?: string;
  handledBy?: string;
  action?: string;
  agentId?: string;
  targetId?: string;
  params: Record<string, unknown>;
};

type HybridPlan = {
  planId: string;
  platformLabel?: string;
  flightProfile: {
    heading: number;
    speed: number;
    height: number;
  };
  targetTypes: string[];
  strikeAssetLabels: string[];
  assignBeforeStrike: boolean;
  allowDirectStrikeWithoutHandle: boolean;
  launchWpk: string;
};

export function buildHybridFastDecision(input: {
  scenario: LoadedScenario;
  snapshot: RuntimeSnapshot;
  tickId: number;
  previousTicks: PreviousTick[];
  executionMemory?: ExecutionRecord[];
}): { proposals: Proposal[]; reviewDecision: ReviewDecision; plan: HybridPlan } {
  const plan = resolveHybridPlan(input.scenario);
  const executions = collectExecutionRecords(
    input.previousTicks,
    input.snapshot,
    input.executionMemory,
  );
  const platform = selectPlatform(input.snapshot, plan);
  const commands: ControlPlaneCommand[] = [];
  const artifacts: Array<Record<string, unknown>> = [];

  if (platform) {
    const platformId = String(platform.agentId ?? platform.id);
    const flightCommand = nextFlightProfileCommand(platform, executions, platformId, plan);
    if (flightCommand) {
      commands.push(
        makeCommand(input, platformId, flightCommand.action, flightCommand.params),
      );
    }

    if (flightProfileMaintained(commands, executions, platform, platformId, plan)) {
      const targets = selectTargets(input.snapshot, platform, plan, executions);
      const plannedExecutions: ExecutionRecord[] = [];
      for (const target of targets) {
        const targetId = String(target.targetId ?? target.id);
        const handleAgentIds = normalizeStringArray(
          target.handleAgentIds ?? target.handleagentsId ?? target.weaponIds ?? target.missileIds,
        );
        const executionView = [...executions, ...plannedExecutions];
        const strikeAssetId = selectStrikeAssetId(
          input.snapshot,
          platform,
          plan,
          handleAgentIds,
          executionView,
        );
        const assigned = hasAccepted(executions, {
          action: "ASSIGN_HANDLE_AGENTS",
          targetId,
        });
        const strikeParams = buildStrikeParams(target, targetId, plan);

        artifacts.push({
          type: "strike_target_detection",
          targetId,
          sourceAgentId: String(target.sourceAgentId ?? target.detectedBy ?? platformId),
          targetName: String(target.targetName ?? target.label ?? targetId),
          targetType: String(target.targetType ?? target.type ?? "detected"),
          location: target.location ?? target.position ?? {},
          handleAgentIds,
          strikeAssetId,
        });

        if (plan.assignBeforeStrike && handleAgentIds.length > 0 && !assigned) {
          const command = makeCommand(input, platformId, "ASSIGN_HANDLE_AGENTS", {
            targetId,
            handleAgentIds,
            source: "runtime-agent-fast",
          });
          commands.push(command);
          plannedExecutions.push(executionRecordFromCommand(command, "pending"));
        } else if (
          strikeAssetId &&
          strikeParams.Location &&
          (assigned || plan.allowDirectStrikeWithoutHandle)
        ) {
          const command = makeCommand(input, strikeAssetId, "wTWpSCUl", strikeParams);
          commands.push(command);
          plannedExecutions.push(executionRecordFromCommand(command, "pending"));
        }
      }
    }
  }

  const proposals =
    commands.length > 0 || artifacts.length > 0
      ? [
          {
            proposalId: `proposal_fast-strike-executor_${input.tickId}`,
            agentId: "fast-strike-executor",
            tickId: input.tickId,
            type: "command" as const,
            confidence: 0.98,
            rationale: buildRationale(commands, artifacts),
            actions: [],
            commands,
            artifacts,
            consumes: ["snapshot", "commandAcks", "activePlan"],
          },
        ]
      : [];

  return {
    proposals,
    reviewDecision: {
      tickId: input.tickId,
      approvedActions: [],
      approvedCommands: commands,
      rejectedActions: [],
      notes:
        commands.length > 0
          ? [`fast local reviewer approved ${commands.length} command(s) from ${plan.planId}.`]
          : ["fast local reviewer found no executable commands for this tick."],
    },
    plan,
  };
}

function resolveHybridPlan(scenario: LoadedScenario): HybridPlan {
  const loadedPlan = scenario.plans?.[0];
  const data = loadedPlan?.data ?? {};
  const goals = Array.isArray(data.goals) ? data.goals : [];
  const flightGoal = goals.find(
    (goal): goal is Record<string, unknown> =>
      isRecord(goal) && String(goal.id ?? "") === "maintain-flight-profile",
  );
  const strikeGoal = goals.find(
    (goal): goal is Record<string, unknown> =>
      isRecord(goal) && String(goal.id ?? "") === "strike-detected-target",
  );
  const desired = isRecord(flightGoal?.desired) ? flightGoal.desired : {};
  const policy = isRecord(strikeGoal?.policy) ? strikeGoal.policy : {};
  const trigger = isRecord(strikeGoal?.trigger) ? strikeGoal.trigger : {};
  const platformSelector = isRecord(flightGoal?.platformSelector)
    ? flightGoal.platformSelector
    : {};

  return {
    planId: String(data.planId ?? loadedPlan?.name ?? "builtin-hybrid-plan"),
    platformLabel: stringValue(platformSelector.label) ?? parseLabelSubject(stringValue(flightGoal?.subject)),
    flightProfile: {
      heading: numberValue(desired.heading, 110),
      speed: numberValue(desired.speed, 300),
      height: numberValue(desired.height, 3000),
    },
    targetTypes:
      normalizeStringArray(trigger.targetTypes).length > 0
        ? normalizeStringArray(trigger.targetTypes)
        : ["air_platform", "ground_target", "AWC", "CCA", "bunker", "fort", "碉堡"],
    strikeAssetLabels:
      firstNonEmptyStringArray(policy.strikeAssetLabels, policy.strikeAssetLabel, policy.assetLabels).length > 0
        ? firstNonEmptyStringArray(policy.strikeAssetLabels, policy.strikeAssetLabel, policy.assetLabels)
        : ["UYK", "KD88", "missile", "导弹", "mounted_asset", "precision_strike"],
    assignBeforeStrike: booleanValue(policy.assignBeforeStrike, true),
    allowDirectStrikeWithoutHandle: booleanValue(policy.allowDirectStrikeWithoutHandle, true),
    launchWpk: stringValue(policy.launchWpk) ?? "route0",
  };
}

function collectExecutionRecords(
  previousTicks: PreviousTick[],
  snapshot: RuntimeSnapshot,
  executionMemory: ExecutionRecord[] = [],
): ExecutionRecord[] {
  const records: ExecutionRecord[] = [...executionMemory];
  for (const tick of previousTicks) {
    const commandsById = new Map<string, ControlPlaneCommand>();
    const proposals = Array.isArray(tick.proposals) ? tick.proposals : [];
    for (const proposal of proposals) {
      if (!isRecord(proposal) || !Array.isArray(proposal.commands)) continue;
      for (const command of proposal.commands) {
        if (isRecord(command) && typeof command.commandId === "string") {
          commandsById.set(command.commandId, command as ControlPlaneCommand);
        }
      }
    }

    const dispatchResult = isRecord(tick.dispatchResult) ? tick.dispatchResult : {};
    const results = Array.isArray(dispatchResult.results)
      ? (dispatchResult.results as BatchDispatchResponse["results"])
      : [];
    for (const result of results) {
      const command = commandsById.get(result.commandId);
      const payload = isRecord(command?.payload) ? command.payload : {};
      const params = isRecord(payload.params) ? payload.params : {};
      records.push({
        commandId: result.commandId,
        status: result.status,
        handledBy: result.handledBy,
        action: stringValue(payload.action),
        agentId: stringValue(payload.agent_id),
        targetId: stringValue(params.targetId) ?? stringValue(payload.targetId),
        params,
      });
    }
  }

  for (const ack of snapshot.commandAcks) {
    const params = isRecord(ack.params) ? ack.params : {};
    if (typeof ack.commandId !== "string") continue;
    records.push({
      commandId: ack.commandId,
      status: stringValue(ack.status),
      handledBy: stringValue(ack.handledBy),
      action: stringValue(ack.action),
      agentId: stringValue(ack.agentId) ?? stringValue(ack.agent_id),
      targetId: stringValue(ack.targetId) ?? stringValue(params.targetId),
      params,
    });
  }

  return records;
}

function selectPlatform(snapshot: RuntimeSnapshot, plan: HybridPlan): Record<string, unknown> | null {
  if (snapshot.platforms.length === 0) return null;
  if (!plan.platformLabel) return snapshot.platforms[0] ?? null;
  const expected = plan.platformLabel.toLowerCase();
  return (
    snapshot.platforms.find((platform) =>
      [
        platform.label,
        platform.displayName,
        platform.agentLabel,
        platform.agentName,
        platform.agentId,
        platform.id,
      ]
        .map((value) => String(value ?? "").toLowerCase())
        .some((value) => value === expected || value.includes(expected)),
    ) ??
    snapshot.platforms[0] ??
    null
  );
}

function selectTargets(
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
  executions: ExecutionRecord[],
): Record<string, unknown>[] {
  const platformId = String(platform.agentId ?? platform.id ?? "");
  const targetPool =
    snapshot.targets.length > 0
      ? snapshot.targets
      : hostilePlatformTargets(snapshot, platform, plan);
  const candidates = targetPool.filter((target) => {
    const targetId = String(target.targetId ?? target.id ?? "");
    if (!targetId || targetId === platformId) return false;
    if (hasExecutableStrikeAccepted(executions, snapshot, platform, plan, targetId)) return false;
    const sourceAgentId = String(target.sourceAgentId ?? target.detectedBy ?? "");
    const sourceMatches = !sourceAgentId || sourceAgentId === platformId;
    const typeText = [
      target.targetType,
      target.type,
      target.targetName,
      target.label,
      target.relationLabel,
    ]
      .map((value) => String(value ?? "").toLowerCase())
      .join(" ");
    const typeMatches =
      plan.targetTypes.length === 0 ||
      plan.targetTypes.some((entry) => typeText.includes(entry.toLowerCase()));
    return sourceMatches && (typeMatches || isHostileContact(platform, target));
  });

  return candidates.sort((left, right) => numberValue(left.distance, Number.MAX_SAFE_INTEGER) -
    numberValue(right.distance, Number.MAX_SAFE_INTEGER));
}

function hostilePlatformTargets(
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
): Record<string, unknown>[] {
  const platformId = String(platform.agentId ?? platform.id ?? "");
  const platformSide = stringValue(platform.iffcode) ?? stringValue(platform.group);
  return snapshot.platforms
    .filter((candidate) => {
      const candidateId = entityId(candidate);
      if (!candidateId || candidateId === platformId) return false;
      if (isMountedChild(candidate, platformId)) return false;
      if (isStrikeAsset(candidate, platformId, plan)) return false;
      const candidateSide = stringValue(candidate.iffcode) ?? stringValue(candidate.group);
      return Boolean(platformSide && candidateSide && platformSide !== candidateSide);
    })
    .map((candidate) => {
      const targetId = entityId(candidate) ?? "";
      const targetPosition = positionOf(candidate);
      return {
        ...candidate,
        targetId,
        sourceAgentId: platformId,
        targetName:
          stringValue(candidate.displayName) ??
          stringValue(candidate.label) ??
          targetId,
        targetType: "air_platform",
        location: targetPosition,
        distance: targetPosition ? approximateDistanceMeters(platform, targetPosition) : undefined,
      };
    });
}

function selectStrikeAssetId(
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
  handleAgentIds: string[],
  executions: ExecutionRecord[],
): string | undefined {
  const explicitHandle = handleAgentIds[0];
  if (explicitHandle) return explicitHandle;

  const platformId = String(platform.agentId ?? platform.id ?? "");
  const candidates = snapshot.platforms
    .filter((candidate) => {
      const candidateId = entityId(candidate);
      if (!candidateId || candidateId === platformId) return false;
      if (!isStrikeAsset(candidate, platformId, plan)) return false;
      if (isMountedChild(candidate, platformId) && !isNearPlatform(candidate, platform)) return false;
      const status = String(candidate.status ?? "").toLowerCase();
      if (["destroyed", "removed", "dead", "inactive"].includes(status)) return false;
      return !hasBlockingStrikeExecution(executions, snapshot, platform, plan, candidateId);
    })
    .map((candidate) => ({
      id: entityId(candidate),
      score: strikeAssetScore(candidate, platform, platformId, plan),
    }))
    .filter((candidate): candidate is { id: string; score: number } => Boolean(candidate.id))
    .sort((left, right) => right.score - left.score);
  return candidates[0]?.id;
}

function strikeAssetScore(
  candidate: Record<string, unknown>,
  platform: Record<string, unknown>,
  platformId: string,
  plan: HybridPlan,
) {
  let score = 0;
  if (isMountedChild(candidate, platformId)) score += 100;
  const candidateSide = stringValue(candidate.iffcode) ?? stringValue(candidate.group);
  const platformSide = stringValue(platform.iffcode) ?? stringValue(platform.group);
  if (candidateSide && platformSide && candidateSide === platformSide) score += 30;
  const text = platformText(candidate);
  for (const label of plan.strikeAssetLabels) {
    if (text.includes(label.toLowerCase())) score += 20;
  }
  const status = String(candidate.status ?? "").toLowerCase();
  if (status === "running" || status === "active" || status === "loaded") score += 10;
  return score;
}

function isStrikeAsset(
  candidate: Record<string, unknown>,
  platformId: string,
  plan: HybridPlan,
) {
  if (isMountedChild(candidate, platformId)) return true;
  const text = platformText(candidate);
  return plan.strikeAssetLabels.some((label) => text.includes(label.toLowerCase()));
}

function isMountedChild(candidate: Record<string, unknown>, platformId: string) {
  const parentAgentId =
    stringValue(candidate.parentAgentId) ??
    stringValue(candidate.parentId) ??
    stringValue(candidate.mountParentId);
  if (parentAgentId === platformId) return true;
  const asmParentPath = stringValue(candidate.asmParentPath);
  return Boolean(asmParentPath && asmParentPath.split("/").includes(platformId));
}

function platformText(platform: Record<string, unknown>) {
  return [
    platform.label,
    platform.agentLabel,
    platform.displayName,
    platform.agentName,
    platform.name,
    platform.agentKey,
    platform.role,
    Array.isArray(platform.capabilities) ? platform.capabilities.join(" ") : platform.capabilities,
  ]
    .map((value) => String(value ?? "").toLowerCase())
    .join(" ");
}

function isNearPlatform(candidate: Record<string, unknown>, platform: Record<string, unknown>) {
  const left = positionOf(candidate);
  const right = positionOf(platform);
  if (!left || !right) return true;
  return (
    Math.abs(left.lon - right.lon) <= 0.02 &&
    Math.abs(left.lat - right.lat) <= 0.02 &&
    Math.abs(left.hgt - right.hgt) <= 500
  );
}

function positionOf(platform: Record<string, unknown>) {
  const position = isRecord(platform.position) ? platform.position : undefined;
  if (!position) return undefined;
  const lon = numericValue(position.lon) ?? numericValue(position.lng);
  const lat = numericValue(position.lat);
  const hgt = numericValue(position.hgt) ?? numericValue(position.alt) ?? numericValue(position.height) ?? 0;
  if (lon === undefined || lat === undefined) return undefined;
  return { lon, lat, hgt };
}

function approximateDistanceMeters(
  platform: Record<string, unknown>,
  targetPosition: { lon: number; lat: number; hgt: number },
) {
  const sourcePosition = positionOf(platform);
  if (!sourcePosition) return undefined;
  const avgLat = ((sourcePosition.lat + targetPosition.lat) / 2) * Math.PI / 180;
  const dx = (targetPosition.lon - sourcePosition.lon) * 111_320 * Math.cos(avgLat);
  const dy = (targetPosition.lat - sourcePosition.lat) * 110_540;
  const dz = targetPosition.hgt - sourcePosition.hgt;
  return Math.sqrt(dx * dx + dy * dy + dz * dz);
}

function entityId(platform: Record<string, unknown>) {
  return stringValue(platform.agentId) ?? stringValue(platform.id);
}

function hasExecutableStrikeAccepted(
  executions: ExecutionRecord[],
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
  targetId: string,
) {
  const platformId = String(platform.agentId ?? platform.id ?? "");
  return executions.some((record) => {
    if (!isCompletedStatus(record.status)) return false;
    if (record.action !== "wTWpSCUl") return false;
    if (record.targetId !== targetId) return false;
    if (!record.agentId || record.agentId === platformId) return false;
    return isStrikeExecutionConfirmed(snapshot, platform, plan, record.agentId);
  });
}

function hasBlockingStrikeExecution(
  executions: ExecutionRecord[],
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
  strikeAssetId: string,
) {
  return executions.some((record) => {
    if (record.action !== "wTWpSCUl") return false;
    if (record.agentId !== strikeAssetId) return false;
    if (isRejectedStatus(record.status)) return false;
    if (!isCompletedStatus(record.status)) return true;
    return isStrikeExecutionConfirmed(snapshot, platform, plan, strikeAssetId);
  });
}

function isStrikeExecutionConfirmed(
  snapshot: RuntimeSnapshot,
  platform: Record<string, unknown>,
  plan: HybridPlan,
  strikeAssetId: string,
) {
  const platformId = String(platform.agentId ?? platform.id ?? "");
  const strikeAsset = snapshot.platforms.find((candidate) => entityId(candidate) === strikeAssetId);
  if (!strikeAsset) return true;
  if (!isStrikeAsset(strikeAsset, platformId, plan)) return true;
  if (isLaunchLikeStatus(strikeAsset.status)) return true;
  if (isMountedChild(strikeAsset, platformId) && isNearPlatform(strikeAsset, platform)) {
    return false;
  }
  return true;
}

function isLaunchLikeStatus(status: unknown) {
  const value = String(status ?? "").toLowerCase();
  return [
    "launched",
    "inflight",
    "in-flight",
    "flying",
    "released",
    "detached",
    "expended",
    "spent",
  ].includes(value);
}

function buildStrikeParams(
  target: Record<string, unknown>,
  targetId: string,
  plan: HybridPlan,
): Record<string, unknown> {
  const location = normalizeLocation(target.entityLocation) ??
    normalizeLocation(target.location) ??
    normalizeLocation(target.position) ??
    normalizeLocation(target);
  return {
    targetId,
    LaunchWpk: plan.launchWpk,
    ...(location ? { Location: location } : {}),
    source: "runtime-agent-fast",
  };
}

function normalizeLocation(value: unknown): Record<string, number> | undefined {
  if (!isRecord(value)) return undefined;
  const lon = numericValue(value.lon) ?? numericValue(value.lng) ?? numericValue(value.longitude);
  const lat = numericValue(value.lat) ?? numericValue(value.latitude);
  const hgt = numericValue(value.hgt) ?? numericValue(value.alt) ?? numericValue(value.height) ?? 0;
  if (lon === undefined || lat === undefined) return undefined;
  return { lon, lat, hgt };
}

function isHostileContact(
  platform: Record<string, unknown>,
  target: Record<string, unknown>,
) {
  const platformIff =
    stringValue(platform.iffcode) ??
    stringValue(platform.group) ??
    stringValue(platform.role);
  const targetIff =
    stringValue(target.targetIffcode) ??
    stringValue(target.iffcode) ??
    stringValue(target.group) ??
    stringValue(target.role);
  if (platformIff && targetIff && platformIff !== targetIff) {
    return true;
  }

  const platformLabel = (
    stringValue(platform.label) ??
    stringValue(platform.agentLabel) ??
    stringValue(platform.displayName)
  )?.toLowerCase();
  const targetLabel = (
    stringValue(target.label) ??
    stringValue(target.targetName)
  )?.toLowerCase();
  return Boolean(platformLabel && targetLabel && !targetLabel.includes(platformLabel));
}

function makeCommand(
  input: { scenario: LoadedScenario; tickId: number },
  agentId: string,
  action: string,
  params: Record<string, unknown>,
): ControlPlaneCommand {
  const targetPart = typeof params.targetId === "string" ? `:${params.targetId}` : "";
  return {
    commandId: `cmd_fast_${input.tickId}_${action.toLowerCase()}${targetPart}`.replace(/[^a-zA-Z0-9_-]+/g, "_"),
    actor: {
      actorId: "fast-strike-executor",
      actorType: "agent",
      roles: ["runtime_fast_executor"],
      scopes: ["environment.read", "world.write"],
      sourceAdapter: "runtime-agent",
    },
    name: "world.entity.command.action",
    version: "v1",
    execution: {
      dryRun: false,
      idempotencyKey: `${input.scenario.recordSig}:fast:${action}:${agentId}${targetPart}`,
      priority: "high",
    },
    payload: {
      agent_id: agentId,
      action,
      params,
    },
  };
}

function executionRecordFromCommand(
  command: ControlPlaneCommand,
  status: string,
): ExecutionRecord {
  const payload = isRecord(command.payload) ? command.payload : {};
  const params = isRecord(payload.params) ? payload.params : {};
  return {
    commandId: command.commandId,
    status,
    action: stringValue(payload.action),
    agentId: stringValue(payload.agent_id),
    targetId: stringValue(params.targetId) ?? stringValue(payload.targetId),
    params,
  };
}

function nextFlightProfileCommand(
  platform: Record<string, unknown>,
  executions: ExecutionRecord[],
  platformId: string,
  plan: HybridPlan,
): { action: "Heading" | "Height" | "Speed"; params: Record<string, unknown> } | undefined {
  const headingSatisfied =
    hasAccepted(executions, { agentId: platformId, action: "Heading" }) ||
    headingMatches(platform, plan.flightProfile.heading);
  const speedSatisfied =
    hasAccepted(executions, { agentId: platformId, action: "Speed" }) ||
    speedMatches(platform, plan.flightProfile.speed);
  const heightSatisfied =
    hasAccepted(executions, { agentId: platformId, action: "Height" }) ||
    heightMatches(platform, plan.flightProfile.height);

  if (!headingSatisfied) {
    return { action: "Heading", params: { heading: plan.flightProfile.heading } };
  }
  if (!speedSatisfied) {
    return { action: "Speed", params: { speed: plan.flightProfile.speed } };
  }
  if (!heightSatisfied) {
    return { action: "Height", params: { height: plan.flightProfile.height } };
  }
  return undefined;
}

function flightProfileMaintained(
  newCommands: ControlPlaneCommand[],
  executions: ExecutionRecord[],
  platform: Record<string, unknown>,
  platformId: string,
  plan: HybridPlan,
) {
  const hasNewFlightCommand = newCommands.some((command) => {
    const action = String(command.payload.action ?? "");
    return ["Heading", "Height", "Speed"].includes(action);
  });
  if (hasNewFlightCommand) return false;
  return (
    (hasAccepted(executions, { agentId: platformId, action: "Heading" }) ||
      headingMatches(platform, plan.flightProfile.heading)) &&
    (hasAccepted(executions, { agentId: platformId, action: "Speed" }) ||
      speedMatches(platform, plan.flightProfile.speed)) &&
    (hasAccepted(executions, { agentId: platformId, action: "Height" }) ||
      heightMatches(platform, plan.flightProfile.height))
  );
}

function headingMatches(platform: Record<string, unknown>, desiredHeading: number) {
  const current = numericValue(platform.heading) ?? numericValue(platform.azimuth);
  if (current === undefined) return false;
  const delta = Math.abs((((current - desiredHeading) % 360) + 540) % 360 - 180);
  return delta <= 5;
}

function speedMatches(platform: Record<string, unknown>, desiredSpeed: number) {
  const current = numericValue(platform.speed) ?? numericValue(platform.speed0);
  if (current === undefined) return false;
  return Math.abs(current - desiredSpeed) <= 5;
}

function heightMatches(platform: Record<string, unknown>, desiredHeight: number) {
  const position = isRecord(platform.position) ? platform.position : undefined;
  const current =
    numericValue(platform.height) ??
    numericValue(platform.hgt) ??
    numericValue(platform.alt) ??
    numericValue(position?.hgt) ??
    numericValue(position?.alt) ??
    numericValue(position?.height);
  if (current === undefined) return false;
  return Math.abs(current - desiredHeight) <= 25;
}

function hasAccepted(
  executions: ExecutionRecord[],
  filter: { action: string; agentId?: string; targetId?: string },
) {
  return executions.some((record) => {
    if (!isCompletedStatus(record.status)) return false;
    if (record.action !== filter.action) return false;
    if (filter.agentId && record.agentId !== filter.agentId) return false;
    if (filter.targetId && record.targetId !== filter.targetId) return false;
    return true;
  });
}

function hasBlockingExecution(
  executions: ExecutionRecord[],
  filter: { action: string; agentId?: string; targetId?: string },
) {
  return executions.some((record) => {
    if (isRejectedStatus(record.status)) return false;
    if (record.action !== filter.action) return false;
    if (filter.agentId && record.agentId !== filter.agentId) return false;
    if (filter.targetId && record.targetId !== filter.targetId) return false;
    return true;
  });
}

function isCompletedStatus(status: unknown) {
  const value = String(status ?? "").toLowerCase();
  return ["accepted", "applied", "ok", "success", "succeeded"].includes(value);
}

function isRejectedStatus(status: unknown) {
  const value = String(status ?? "").toLowerCase();
  return ["rejected", "failed", "error", "denied", "cancelled", "canceled"].includes(value);
}

function buildRationale(
  commands: ControlPlaneCommand[],
  artifacts: Array<Record<string, unknown>>,
) {
  if (commands.length === 0 && artifacts.length > 0) {
    return "fast executor detected a strike target and is waiting for executable conditions.";
  }
  return `fast executor generated ${commands.length} command(s): ${commands
    .map((command) => String(command.payload.action ?? command.name))
    .join(", ")}`;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value) && typeof value === "object" && !Array.isArray(value);
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.length > 0 ? value : undefined;
}

function numberValue(value: unknown, fallback: number): number {
  const number = Number(value);
  return Number.isFinite(number) ? number : fallback;
}

function numericValue(value: unknown): number | undefined {
  const number = Number(value);
  return Number.isFinite(number) ? number : undefined;
}

function booleanValue(value: unknown, fallback: boolean): boolean {
  return typeof value === "boolean" ? value : fallback;
}

function normalizeStringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0)
    : [];
}

function firstNonEmptyStringArray(...values: unknown[]): string[] {
  for (const value of values) {
    const normalized = normalizeStringArray(value);
    if (normalized.length > 0) return normalized;
    if (typeof value === "string" && value.length > 0) return [value];
  }
  return [];
}

function parseLabelSubject(subject: string | undefined): string | undefined {
  if (!subject) return undefined;
  const match = subject.match(/^label:(.+)$/i);
  return match?.[1]?.trim();
}
