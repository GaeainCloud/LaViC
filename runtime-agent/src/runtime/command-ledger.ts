import { createHash } from "node:crypto";

// ---------------------------------------------------------------------------
// Dispatch plan
// ---------------------------------------------------------------------------

export interface DispatchPlan {
  dispatchPlanId: string;
  taskGoalId: string;
  executorId: string;
  commandExecutorId?: string;
  contractId?: string;
  contractDigest?: string;
  invocationKind?: "one_shot" | "repeatable" | "continuous" | "stateful" | "script_only";
  actionKeyword: string;
  targetRefs: string[];
  resourceSelectors: string[];
  params: Record<string, unknown>;
  riskLevel: "low" | "medium" | "high";
  approvalRequired: boolean;
  retryPolicy?: {
    agentMayRetry: boolean;
    retryRequiresNewCommandId: boolean;
  };
  completionEvidenceRequired?: boolean;
  semanticKey: string;
  snapshotRef?: string;
}

// ---------------------------------------------------------------------------
// Command lifecycle
// ---------------------------------------------------------------------------

export type CommandLedgerStatus =
  | "planned"
  | "resources_locked"
  | "delivery_unknown"
  | "dispatching"
  | "engine_accepted"
  | "engine_rejected"
  | "waiting_launch_confirmation"
  | "waiting_projectile_outcome"
  | "waiting_feedback"
  | "feedback_received"
  | "completed"
  | "failed"
  | "replan_required"
  | "timeout"
  | "cancelled";

export interface CommandAck {
  status: "accepted" | "rejected";
  rawStatus: string;
  handledBy?: string;
  errors?: Array<Record<string, unknown>>;
  receivedAtTick: number;
}

export interface EngineFeedback {
  feedbackId: string;
  commandId?: string;
  type: string;
  snapshotRef?: string;
  eventCursor?: string;
  payload: Record<string, unknown>;
  simTime?: number;
  receivedAtTick: number;
}

export interface PlatformOutcome {
  outcomeId: string;
  taskGoalId: string;
  commandId: string;
  result: "waiting" | "succeeded" | "failed" | "replan_required" | "manual_required";
  reason: string;
  evidenceRefs: string[];
  nextAction?: "wait" | "release_resources" | "replan" | "manual_review";
  attemptResult?: StrikeAttemptResult;
  expectedTargetRefs?: string[];
  actualTargetRefs?: string[];
  contributionTargetRefs?: string[];
  effectSourceAgentIds?: string[];
  terminalFeedbackId?: string;
  evaluatedAtTick: number;
}

export type StrikeAttemptResult =
  | "pending"
  | "hit_expected"
  | "objective_satisfied_external"
  | "off_target"
  | "miss"
  | "launch_not_established"
  | "lost"
  | "timeout"
  | "failed"
  | "cancelled";

export type ProjectileTerminalOutcome =
  | "hit_intended"
  | "hit_other"
  | "area_effect"
  | "miss"
  | "intercepted"
  | "self_destruct"
  | "lost";

export interface CommandLedgerEntry {
  commandId: string;
  taskGoalId: string;
  dispatchPlanId: string;
  semanticKey: string;
  actionKeyword?: string;
  snapshotRef?: string;
  targetRefs: string[];
  resourceIds: string[];
  status: CommandLedgerStatus;
  dispatchAttempt: number;
  ack?: CommandAck;
  acceptedAtTick?: number;
  launchConfirmedAtTick?: number;
  launchEvidence?: Record<string, unknown>;
  projectileTerminalAtTick?: number;
  projectileOutcome?: ProjectileTerminalOutcome;
  projectileTerminalEvidence?: Record<string, unknown>;
  targetEffectAtTick?: number;
  replanRequestedAtTick?: number;
  feedbackRefs: string[];
  actualTargetRefs?: string[];
  contributionTargetRefs?: string[];
  effectSourceAgentIds?: string[];
  attemptResult?: StrikeAttemptResult;
  terminalFeedbackId?: string;
  terminalAtTick?: number;
  outcome?: PlatformOutcome;
  createdAtTick: number;
  updatedAtTick: number;
}

export interface CreateCommandLedgerEntryInput {
  commandId: string;
  plan: DispatchPlan;
  tickId: number;
}

export type CreateCommandLedgerEntryResult =
  | { created: true; entry: CommandLedgerEntry }
  | { created: false; entry: CommandLedgerEntry; reason: "duplicate_semantic_key" };

const TERMINAL_COMMAND_STATUSES: CommandLedgerStatus[] = [
  "completed",
  "failed",
  "replan_required",
  "timeout",
  "cancelled",
  "engine_rejected",
];

export function isPhysicalLaunchAction(actionKeyword: string | undefined): boolean {
  return actionKeyword?.trim().toLowerCase() === "wtwpscul";
}

// ---------------------------------------------------------------------------
// CommandLedger
// ---------------------------------------------------------------------------

export class CommandLedger {
  #entries = new Map<string, CommandLedgerEntry>();
  #semanticIndex = new Map<string, string>();

  restore(entries: CommandLedgerEntry[]): void {
    this.#entries = new Map(structuredClone(entries).map((e) => [e.commandId, {
      ...e,
      actualTargetRefs: e.actualTargetRefs ?? [],
      contributionTargetRefs: e.contributionTargetRefs ?? [],
      effectSourceAgentIds: e.effectSourceAgentIds ?? [],
      attemptResult: e.attemptResult ?? "pending",
    }]));
    this.#semanticIndex = new Map(entries.map((e) => [e.semanticKey, e.commandId]));
  }
  recordDeliveryUnknown(id: string, tickId: number) { return this.#patch(id, tickId, { status: "delivery_unknown" }); }
  list(): CommandLedgerEntry[] {
    return Array.from(this.#entries.values())
      .sort((left, right) => {
        if (left.createdAtTick !== right.createdAtTick) {
          return left.createdAtTick - right.createdAtTick;
        }
        return left.commandId.localeCompare(right.commandId);
      });
  }

  get(commandId: string): CommandLedgerEntry | undefined {
    return this.#entries.get(commandId);
  }

  findActiveBySemanticKey(semanticKey: string): CommandLedgerEntry | undefined {
    const commandId = this.#semanticIndex.get(semanticKey);
    if (!commandId) return undefined;
    const entry = this.#entries.get(commandId);
    if (!entry || this.isTerminal(entry.status)) return undefined;
    return entry;
  }

  createPlanned(input: CreateCommandLedgerEntryInput): CreateCommandLedgerEntryResult {
    const existing = this.findActiveBySemanticKey(input.plan.semanticKey);
    if (existing) {
      return { created: false, entry: existing, reason: "duplicate_semantic_key" };
    }

    const entry: CommandLedgerEntry = {
      commandId: input.commandId,
      taskGoalId: input.plan.taskGoalId,
      dispatchPlanId: input.plan.dispatchPlanId,
      semanticKey: input.plan.semanticKey,
      actionKeyword: input.plan.actionKeyword,
      snapshotRef: input.plan.snapshotRef,
      targetRefs: [...input.plan.targetRefs],
      resourceIds: [],
      status: "planned",
      dispatchAttempt: 0,
      feedbackRefs: [],
      actualTargetRefs: [],
      contributionTargetRefs: [],
      effectSourceAgentIds: [],
      attemptResult: "pending",
      createdAtTick: input.tickId,
      updatedAtTick: input.tickId,
    };
    this.#entries.set(entry.commandId, entry);
    this.#semanticIndex.set(entry.semanticKey, entry.commandId);
    return { created: true, entry };
  }

  recordResourcesLocked(commandId: string, resourceIds: string[], tickId: number): CommandLedgerEntry | undefined {
    return this.#patch(commandId, tickId, {
      status: "resources_locked",
      resourceIds: [...resourceIds],
    });
  }

  recordDispatchAttempt(commandId: string, tickId: number): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    if (!current) return undefined;
    return this.#patch(commandId, tickId, {
      status: "dispatching",
      dispatchAttempt: current.dispatchAttempt + 1,
    });
  }

  recordAck(commandId: string, ack: Omit<CommandAck, "receivedAtTick">, tickId: number): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    const status: CommandLedgerStatus =
      ack.status === "accepted"
        ? isPhysicalLaunchAction(current?.actionKeyword)
          ? "waiting_launch_confirmation"
          : "waiting_feedback"
        : "engine_rejected";
    return this.#patch(commandId, tickId, {
      status,
      ack: { ...ack, receivedAtTick: tickId },
      acceptedAtTick: ack.status === "accepted" ? tickId : current?.acceptedAtTick,
    });
  }

  recordLaunchConfirmation(
    commandId: string,
    evidence: Record<string, unknown>,
    tickId: number,
  ): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    if (!current || current.launchConfirmedAtTick !== undefined) return undefined;
    return this.#patch(commandId, tickId, {
      status: "waiting_projectile_outcome",
      launchConfirmedAtTick: tickId,
      launchEvidence: structuredClone(evidence),
    });
  }

  attachFeedback(commandId: string, feedback: EngineFeedback, tickId: number): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    if (!current) return undefined;
    if (current.feedbackRefs.includes(feedback.feedbackId)) {
      return undefined;
    }
    const classification = classifyStrikeAttemptFeedback(feedback, current);
    const projectileTerminal = projectileTerminalFromFeedback(feedback);
    const targetEffect = feedbackKind(feedback) === "target_effect";
    const actualTargetRefs = uniqueStrings([
      ...(current.actualTargetRefs ?? []),
      ...(classification?.actualTargetRefs ?? []),
    ]);
    const effectSourceAgentIds = uniqueStrings([
      ...(current.effectSourceAgentIds ?? []),
      ...feedbackEffectSourceAgentIds(feedback),
    ]);
    return this.#patch(commandId, tickId, {
      status: "feedback_received",
      feedbackRefs: [...current.feedbackRefs, feedback.feedbackId],
      actualTargetRefs,
      effectSourceAgentIds,
      attemptResult: preferredAttemptResult(current.attemptResult ?? "pending", classification?.result),
      terminalFeedbackId: classification?.terminal ? feedback.feedbackId : current.terminalFeedbackId,
      terminalAtTick: classification?.terminal ? tickId : current.terminalAtTick,
      projectileTerminalAtTick: projectileTerminal ? tickId : current.projectileTerminalAtTick,
      projectileOutcome: projectileTerminal?.outcome ?? current.projectileOutcome,
      projectileTerminalEvidence: projectileTerminal
        ? structuredClone(projectileTerminal.evidence)
        : current.projectileTerminalEvidence,
      targetEffectAtTick: targetEffect ? tickId : current.targetEffectAtTick,
    });
  }

  recordOutcome(commandId: string, outcome: PlatformOutcome): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    if (!current) return undefined;
    const status = outcome.result === "waiting"
      ? current.status
      : this.#statusFromOutcome(outcome);
    return this.#patch(commandId, outcome.evaluatedAtTick, {
      status,
      outcome,
      actualTargetRefs: uniqueStrings([
        ...(current.actualTargetRefs ?? []),
        ...(outcome.actualTargetRefs ?? []),
      ]),
      contributionTargetRefs: uniqueStrings([
        ...(current.contributionTargetRefs ?? []),
        ...(outcome.contributionTargetRefs ?? []),
      ]),
      effectSourceAgentIds: uniqueStrings([
        ...(current.effectSourceAgentIds ?? []),
        ...(outcome.effectSourceAgentIds ?? []),
      ]),
      attemptResult: preferredAttemptResult(
        current.attemptResult ?? "pending",
        outcome.attemptResult ?? attemptResultFromOutcome(outcome),
      ),
      terminalFeedbackId: outcome.terminalFeedbackId ?? current.terminalFeedbackId,
      terminalAtTick: outcome.result === "waiting" ? current.terminalAtTick : outcome.evaluatedAtTick,
      replanRequestedAtTick: outcome.result === "replan_required"
        ? outcome.evaluatedAtTick
        : current.replanRequestedAtTick,
    });
  }

  cancel(commandId: string, tickId: number): CommandLedgerEntry | undefined {
    return this.#patch(commandId, tickId, { status: "cancelled" });
  }

  isTerminal(status: CommandLedgerStatus): boolean {
    return TERMINAL_COMMAND_STATUSES.includes(status);
  }

  #statusFromOutcome(outcome: PlatformOutcome): CommandLedgerStatus {
    switch (outcome.result) {
      case "waiting":
        return "waiting_feedback";
      case "succeeded":
        return "completed";
      case "failed":
        return "failed";
      case "replan_required":
        return "replan_required";
      case "manual_required":
        return "timeout";
    }
  }

  #patch(
    commandId: string,
    tickId: number,
    changes: Partial<Omit<CommandLedgerEntry, "commandId" | "createdAtTick">>,
  ): CommandLedgerEntry | undefined {
    const current = this.#entries.get(commandId);
    if (!current) return undefined;
    const next: CommandLedgerEntry = {
      ...current,
      ...changes,
      commandId: current.commandId,
      createdAtTick: current.createdAtTick,
      updatedAtTick: tickId,
    };
    this.#entries.set(commandId, next);
    return next;
  }
}

export interface StrikeAttemptFeedbackClassification {
  result: StrikeAttemptResult;
  terminal: boolean;
  expectedTargetRefs: string[];
  actualTargetRefs: string[];
  effectSourceAgentIds: string[];
}

export interface TaskGoalAttemptSummary {
  attemptCount: number;
  activeAttemptCount: number;
  succeededAttemptCount: number;
  failedAttemptCount: number;
  offTargetAttemptCount: number;
  productiveOffTargetAttemptCount: number;
  lastAttemptResult?: StrikeAttemptResult;
  lastExpectedTargetRefs: string[];
  lastActualTargetRefs: string[];
  lastEffectSourceAgentIds: string[];
}

const TERMINAL_TARGET_EFFECTS = new Set(["destroyed", "disabled", "invalid"]);
const TERMINAL_TARGET_EVENT_TYPES = new Set([
  "target_destroyed",
  "target_disabled",
  "target_invalid",
]);
const MISS_EVENT_TYPES = new Set(["weapon_missed", "strike_missed", "miss"]);
const LOST_EVENT_TYPES = new Set([
  "weapon_lost",
  "weapon_expended",
  "weapon_destroyed",
  "weapon_recycled",
  "weapon_self_destructed",
  "weapon_self_destruct",
  "weapon_out_of_fuel",
  "weapon_intercepted",
  "weapon_expired",
  "weapon_lost_tracking",
  "self_destructed",
  "self_destruct",
  "out_of_fuel",
  "intercepted",
  "expired",
  "lost_tracking",
  "lost",
]);

export function feedbackMatchesLedgerEntry(
  feedback: EngineFeedback,
  entry: CommandLedgerEntry,
): boolean {
  const explicitCommandId = firstString(
    feedback.commandId,
    feedback.payload.commandId,
    feedback.payload.command_id,
    feedback.payload.effectCommandId,
    feedback.payload.effect_command_id,
  );
  if (explicitCommandId) return explicitCommandId === entry.commandId;

  const targets = feedbackTargetRefs(feedback);
  const resources = entry.resourceIds.map(normalizeResourceRef);
  if (targets.map(normalizeResourceRef).some((target) => resources.includes(target))) {
    return true;
  }

  const effectSources = feedbackEffectSourceAgentIds(feedback).map(normalizeResourceRef);
  if (effectSources.length > 0) {
    return effectSources.some((source) => resources.includes(source));
  }

  return entry.targetRefs.some((targetRef) => targets.includes(targetRef));
}

export function classifyStrikeAttemptFeedback(
  feedback: EngineFeedback,
  entry: CommandLedgerEntry,
): StrikeAttemptFeedbackClassification | undefined {
  const expectedTargetRefs = uniqueStrings(entry.targetRefs);
  if (expectedTargetRefs.length === 0) return undefined;

  const actualTargetRefs = feedbackTargetRefs(feedback);
  const effectSourceAgentIds = feedbackEffectSourceAgentIds(feedback);
  const explicitCommandId = firstString(
    feedback.commandId,
    feedback.payload.commandId,
    feedback.payload.command_id,
    feedback.payload.effectCommandId,
    feedback.payload.effect_command_id,
  );
  const sourceAttributed = effectSourceAgentIds
    .map(normalizeResourceRef)
    .some((source) => entry.resourceIds.map(normalizeResourceRef).includes(source));
  const assignedResourceAffected = actualTargetRefs
    .map(normalizeResourceRef)
    .some((target) => entry.resourceIds.map(normalizeResourceRef).includes(target));
  const attributed = explicitCommandId === entry.commandId || sourceAttributed;
  const candidates = feedbackCandidateStrings(feedback);
  const projectileTerminal = projectileTerminalFromFeedback(feedback);

  if (projectileTerminal) {
    if (["miss", "intercepted", "self_destruct", "lost"].includes(projectileTerminal.outcome)) {
      return { result: projectileTerminal.outcome === "miss" ? "miss" : "lost", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
    }
    const expectedHit = actualTargetRefs.some((target) => expectedTargetRefs.includes(target));
    if (projectileTerminal.outcome === "hit_intended" ||
        projectileTerminal.outcome === "area_effect" && expectedHit) {
      return { result: "hit_expected", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
    }
    if (projectileTerminal.outcome === "hit_other" || projectileTerminal.outcome === "area_effect") {
      return { result: "off_target", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
    }
  }

  if (candidates.some((candidate) => MISS_EVENT_TYPES.has(candidate)) && attributed) {
    return { result: "miss", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
  }
  if (candidates.some((candidate) => LOST_EVENT_TYPES.has(candidate)) && attributed) {
    return { result: "lost", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
  }

  const terminalEffect = candidates.some((candidate) =>
    TERMINAL_TARGET_EVENT_TYPES.has(candidate) || TERMINAL_TARGET_EFFECTS.has(candidate)
  );
  if (!terminalEffect) return undefined;

  if (assignedResourceAffected) {
    return { result: "lost", terminal: true, expectedTargetRefs, actualTargetRefs, effectSourceAgentIds };
  }

  const expectedHit = actualTargetRefs.some((target) => expectedTargetRefs.includes(target));
  if (expectedHit) {
    return {
      result: attributed || effectSourceAgentIds.length === 0
        ? "hit_expected"
        : "objective_satisfied_external",
      terminal: true,
      expectedTargetRefs,
      actualTargetRefs,
      effectSourceAgentIds,
    };
  }
  if (!attributed || actualTargetRefs.length === 0) return undefined;
  return {
    result: "off_target",
    terminal: true,
    expectedTargetRefs,
    actualTargetRefs,
    effectSourceAgentIds,
  };
}

export function feedbackTargetRefs(feedback: EngineFeedback): string[] {
  const payload = feedback.payload;
  const evidence = objectValue(payload.evidence);
  return uniqueStrings([
    ...stringArray(payload.targetRefs),
    ...stringArray(payload.targetIds),
    firstString(payload.targetId),
    firstString(payload.target_id),
    firstString(payload.entityId),
    firstString(payload.entity_id),
    firstString(payload.canonicalTargetId),
    ...stringArray(evidence.targetRefs),
    ...stringArray(evidence.actualTargetIds),
    firstString(evidence.actualTargetId),
    firstString(evidence.targetId),
  ]);
}

export function feedbackEffectSourceAgentIds(feedback: EngineFeedback): string[] {
  const payload = feedback.payload;
  const evidence = objectValue(payload.evidence);
  return uniqueStrings([
    ...stringArray(payload.effectSourceAgentIds),
    firstString(payload.effectSourceAgentId),
    firstString(payload.effect_source_agent_id),
    firstString(payload.weaponId),
    firstString(payload.weapon_id),
    firstString(evidence.effectSourceAgentId),
    firstString(evidence.projectileAgentId),
  ]);
}

export function feedbackKind(feedback: EngineFeedback): string | undefined {
  const evidence = objectValue(feedback.payload.evidence);
  return firstString(evidence.kind, feedback.payload.kind, feedback.type)
    ?.trim().toLowerCase().replace(/[\s-]+/g, "_");
}

export function projectileTerminalFromFeedback(feedback: EngineFeedback): {
  outcome: ProjectileTerminalOutcome;
  evidence: Record<string, unknown>;
} | undefined {
  if (feedbackKind(feedback) !== "projectile_terminal") return undefined;
  const evidence = objectValue(feedback.payload.evidence);
  const raw = firstString(evidence.outcome, feedback.payload.outcome)?.trim().toLowerCase();
  const allowed: ProjectileTerminalOutcome[] = [
    "hit_intended", "hit_other", "area_effect", "miss", "intercepted", "self_destruct", "lost",
  ];
  if (!raw || !allowed.includes(raw as ProjectileTerminalOutcome)) return undefined;
  return { outcome: raw as ProjectileTerminalOutcome, evidence };
}

export function summarizeTaskGoalAttempts(entries: CommandLedgerEntry[]): TaskGoalAttemptSummary {
  const ordered = [...entries].sort((left, right) =>
    left.updatedAtTick - right.updatedAtTick || left.commandId.localeCompare(right.commandId)
  );
  const latest = ordered.at(-1);
  return {
    attemptCount: ordered.length,
    activeAttemptCount: ordered.filter((entry) => !TERMINAL_COMMAND_STATUSES.includes(entry.status)).length,
    succeededAttemptCount: ordered.filter((entry) =>
      entry.attemptResult === "hit_expected" ||
      entry.attemptResult === "objective_satisfied_external" ||
      entry.status === "completed"
    ).length,
    failedAttemptCount: ordered.filter((entry) =>
      ["off_target", "miss", "launch_not_established", "lost", "timeout", "failed"].includes(entry.attemptResult ?? "pending") ||
      ["failed", "replan_required", "timeout", "engine_rejected"].includes(entry.status)
    ).length,
    offTargetAttemptCount: ordered.filter((entry) => entry.attemptResult === "off_target").length,
    productiveOffTargetAttemptCount: ordered.filter((entry) =>
      entry.attemptResult === "off_target" && (entry.contributionTargetRefs?.length ?? 0) > 0
    ).length,
    lastAttemptResult: latest?.attemptResult,
    lastExpectedTargetRefs: latest?.targetRefs ?? [],
    lastActualTargetRefs: latest?.actualTargetRefs ?? [],
    lastEffectSourceAgentIds: latest?.effectSourceAgentIds ?? [],
  };
}

/**
 * Returns the TaskGoal-level outcome only when all relevant attempts permit a
 * stable aggregate decision. A failed attempt cannot move the TaskGoal out of
 * execution while another command is still active.
 */
export function aggregateTaskGoalOutcome(
  entries: CommandLedgerEntry[],
): PlatformOutcome | undefined {
  const withOutcome = entries.filter((entry) => entry.outcome);
  const succeeded = withOutcome
    .filter((entry) => entry.outcome?.result === "succeeded")
    .sort((left, right) => right.updatedAtTick - left.updatedAtTick)[0];
  if (succeeded?.outcome) return succeeded.outcome;
  if (entries.some((entry) => !TERMINAL_COMMAND_STATUSES.includes(entry.status))) return undefined;

  const priority: PlatformOutcome["result"][] = [
    "manual_required",
    "replan_required",
    "failed",
  ];
  for (const result of priority) {
    const selected = withOutcome
      .filter((entry) => entry.outcome?.result === result)
      .sort((left, right) => right.updatedAtTick - left.updatedAtTick)[0];
    if (selected?.outcome) return selected.outcome;
  }
  return undefined;
}

function feedbackCandidateStrings(feedback: EngineFeedback): string[] {
  const payload = feedback.payload;
  const evidence = objectValue(payload.evidence);
  return uniqueStrings([
    feedback.type,
    firstString(payload.type),
    firstString(payload.eventType),
    firstString(payload.event_type),
    firstString(payload.effectState),
    firstString(payload.effect),
    firstString(payload.effectReason),
    firstString(payload.reason),
    firstString(payload.status),
    firstString(payload.result),
    firstString(evidence.kind),
    firstString(evidence.outcome),
    firstString(evidence.effectState),
    firstString(evidence.effectReason),
    firstString(evidence.terminalReason),
  ]).map((value) => value.trim().toLowerCase().replace(/[\s-]+/g, "_"));
}

function objectValue(value: unknown): Record<string, unknown> {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : {};
}

function attemptResultFromOutcome(outcome: PlatformOutcome): StrikeAttemptResult | undefined {
  if (outcome.result === "failed") return "failed";
  if (outcome.result === "replan_required" && /timeout|no engine feedback/i.test(outcome.reason)) {
    return "timeout";
  }
  return undefined;
}

function preferredAttemptResult(
  current: StrikeAttemptResult,
  next: StrikeAttemptResult | undefined,
): StrikeAttemptResult {
  if (!next) return current;
  const priority: StrikeAttemptResult[] = [
    "pending",
    "cancelled",
    "timeout",
    "failed",
    "launch_not_established",
    "lost",
    "miss",
    "off_target",
    "objective_satisfied_external",
    "hit_expected",
  ];
  return priority.indexOf(next) >= priority.indexOf(current) ? next : current;
}

function normalizeResourceRef(value: string): string {
  const trimmed = value.trim();
  const agent = /^agent:(.+)$/.exec(trimmed)?.[1];
  if (agent) return agent;
  const executor = /^exec\.agent\.([^.]+)(?:\.|$)/.exec(trimmed)?.[1];
  if (executor) return executor;
  const runtimeAction = /^runtime-action:([^:]+)(?::|$)/.exec(trimmed)?.[1];
  return runtimeAction ?? trimmed;
}

function firstString(...values: unknown[]): string | undefined {
  return values.find((value): value is string => typeof value === "string" && value.trim().length > 0)?.trim();
}

function stringArray(value: unknown): string[] {
  if (Array.isArray(value)) {
    return value.filter((entry): entry is string => typeof entry === "string" && entry.trim().length > 0)
      .map((entry) => entry.trim());
  }
  return typeof value === "string" && value.trim().length > 0 ? [value.trim()] : [];
}

function uniqueStrings(values: Array<string | undefined>): string[] {
  return Array.from(new Set(values.filter((value): value is string => Boolean(value))));
}

export function stableCommandId(prefix: string, semanticKey: string): string {
  return `${prefix}_${createHash("sha1").update(semanticKey).digest("hex").slice(0, 16)}`;
}

export function stableSemanticKey(parts: unknown[]): string {
  return createHash("sha256")
    .update(JSON.stringify(parts))
    .digest("hex")
    .slice(0, 32);
}
