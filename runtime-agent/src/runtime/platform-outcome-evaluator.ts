import type { RuntimeSnapshot } from "../schemas/runtime.js";
import type {
  CommandLedgerEntry,
  EngineFeedback,
  PlatformOutcome,
} from "./command-ledger.js";
import {
  classifyStrikeAttemptFeedback,
  feedbackEffectSourceAgentIds,
  isPhysicalLaunchAction,
} from "./command-ledger.js";
import type { TaskGoal } from "./task-goal-types.js";
import {
  geographicDistanceMeters,
  isUsableGeographicCoordinate,
} from "./geospatial.js";
import {
  temporalEvidenceRuleFromCriteria,
  type TemporalEvidenceObservation,
} from "./temporal-evidence-ledger.js";

export interface PlatformOutcomeEvaluatorConfig {
  feedbackTimeoutTicks: number;
  asynchronousEffectTimeoutTicks: number;
  launchConfirmationTimeoutTicks: number;
  projectileEffectReconciliationTicks: number;
}

export const DEFAULT_ASYNCHRONOUS_EFFECT_TIMEOUT_TICKS = 300;
export const DEFAULT_PROJECTILE_EFFECT_RECONCILIATION_TICKS = 8;

export interface PlatformOutcomeEvaluationInput {
  taskGoal: TaskGoal;
  command: CommandLedgerEntry;
  feedback: EngineFeedback[];
  snapshot?: RuntimeSnapshot;
  tickId: number;
  temporalEvidence?: TemporalEvidenceObservation;
  manualReviewRequired?: boolean;
}

export class PlatformOutcomeEvaluator {
  #config: PlatformOutcomeEvaluatorConfig;

  constructor(config: Partial<PlatformOutcomeEvaluatorConfig> = {}) {
    this.#config = {
      feedbackTimeoutTicks: Math.max(1, config.feedbackTimeoutTicks ?? 30),
      asynchronousEffectTimeoutTicks: Math.max(
        config.feedbackTimeoutTicks ?? 30,
        config.asynchronousEffectTimeoutTicks ?? DEFAULT_ASYNCHRONOUS_EFFECT_TIMEOUT_TICKS,
      ),
      launchConfirmationTimeoutTicks: Math.max(
        1,
        config.launchConfirmationTimeoutTicks ?? 30,
      ),
      projectileEffectReconciliationTicks: Math.max(
        1,
        config.projectileEffectReconciliationTicks ?? DEFAULT_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
      ),
    };
  }

  evaluate(input: PlatformOutcomeEvaluationInput): PlatformOutcome {
    const evidence = this.#evidenceRefs(input.feedback);

    if (input.command.status === "engine_rejected") {
      return this.#outcome(input, "failed", "engine rejected command", evidence, "release_resources");
    }

    if (!input.command.ack || input.command.ack.status !== "accepted") {
      return this.#outcome(input, "waiting", "waiting for engine ACK", evidence, "wait");
    }

    const launchFailure = input.feedback.find((feedback) =>
      this.#feedbackErrorCode(feedback) === "launch_not_established"
    );
    if (launchFailure) {
      return this.#outcome(
        input,
        "replan_required",
        "engine did not establish a physical launch; select another executor",
        [launchFailure.feedbackId],
        "replan",
        {
          attemptResult: "launch_not_established",
          expectedTargetRefs: [...input.command.targetRefs],
          actualTargetRefs: [],
          effectSourceAgentIds: [],
          terminalFeedbackId: launchFailure.feedbackId,
        },
      );
    }

    const failureFeedback = input.feedback.find((feedback) => this.#feedbackIndicatesFailure(feedback));
    if (failureFeedback) {
      return this.#outcome(
        input,
        "failed",
        `engine feedback indicates failure: ${failureFeedback.type}`,
        [failureFeedback.feedbackId],
        "release_resources",
      );
    }

    if (isPhysicalLaunchAction(input.command.actionKeyword)) {
      const launchFeedback = input.feedback.find((feedback) => this.#feedbackConfirmsLaunch(feedback));
      const confirmed = input.command.launchConfirmedAtTick !== undefined || Boolean(launchFeedback);
      if (!confirmed) {
        if (
          input.tickId - input.command.ack.receivedAtTick >=
          this.#config.launchConfirmationTimeoutTicks
        ) {
          return this.#outcome(
            input,
            "replan_required",
            `no authoritative launch confirmation after ${this.#config.launchConfirmationTimeoutTicks} tick(s)`,
            evidence.length > 0 ? evidence : [input.command.commandId],
            "replan",
            {
              attemptResult: "launch_not_established",
              expectedTargetRefs: [...input.command.targetRefs],
              actualTargetRefs: [],
              effectSourceAgentIds: [],
            },
          );
        }
        return this.#outcome(
          input,
          "waiting",
          "engine accepted command; waiting for authoritative launch confirmation",
          evidence.length > 0 ? evidence : [input.command.commandId],
          "wait",
        );
      }
    }

    if (this.#successCriteriaSatisfied(
      input.taskGoal,
      input.command,
      input.feedback,
      input.snapshot,
      input.temporalEvidence,
    )) {
      const successEvidence = input.temporalEvidence?.configured
        ? input.temporalEvidence.evidenceRefs
        : evidence;
      return this.#outcome(
        input,
        "succeeded",
        input.temporalEvidence?.configured
          ? input.temporalEvidence.reason
          : "engine feedback satisfies TaskGoal success criteria",
        successEvidence.length > 0 ? successEvidence : [input.command.commandId],
        "release_resources",
        this.#successAttemptDetails(input.command, input.feedback),
      );
    }

    const externalObjective =
      input.tickId - input.command.ack.receivedAtTick >= this.#config.feedbackTimeoutTicks
        ? this.#externallySatisfiedTargetObjective(
          input.taskGoal,
          input.command,
          input.feedback,
          input.snapshot,
        )
        : undefined;
    if (externalObjective) {
      return this.#outcome(
        input,
        "succeeded",
        "expected target objective was satisfied by another attributed effect",
        externalObjective.evidenceRefs,
        "release_resources",
        {
          attemptResult: "objective_satisfied_external",
          expectedTargetRefs: externalObjective.targetRefs,
          actualTargetRefs: externalObjective.targetRefs,
          effectSourceAgentIds: externalObjective.effectSourceAgentIds,
          terminalFeedbackId: externalObjective.terminalFeedbackId,
        },
      );
    }

    // One physical impact may emit terminal effects for both the assigned
    // target and nearby entities. Expected-target success must win over an
    // off-target effect emitted by the same weapon in the same snapshot.
    const terminalAttempt = input.feedback
      .map((feedback) => ({
        feedback,
        classification: classifyStrikeAttemptFeedback(feedback, input.command),
      }))
      .find(({ classification }) =>
        classification?.result === "off_target" ||
        classification?.result === "miss" ||
        classification?.result === "lost"
      );
    if (terminalAttempt?.classification) {
      const { classification, feedback } = terminalAttempt;
      const actualTargets = classification.actualTargetRefs.join(", ") || "none";
      const contributionTargetRefs = classification.result === "off_target"
        ? this.#opposingContributionTargets(classification.actualTargetRefs, input.snapshot, feedback)
        : [];
      const reason = classification.result === "off_target"
        ? contributionTargetRefs.length > 0
          ? `area effect contributed by disabling opposing target(s) ${contributionTargetRefs.join(", ")}; assigned target ${classification.expectedTargetRefs.join(", ")} remains unresolved`
          : `assigned weapon affected unexpected target(s) ${actualTargets}; expected ${classification.expectedTargetRefs.join(", ")}`
        : `assigned weapon ended without satisfying the target effect: ${classification.result}`;
      return this.#outcome(
        input,
        "replan_required",
        reason,
        [feedback.feedbackId],
        "replan",
        {
          attemptResult: classification.result,
          expectedTargetRefs: classification.expectedTargetRefs,
          actualTargetRefs: classification.actualTargetRefs,
          contributionTargetRefs,
          effectSourceAgentIds: classification.effectSourceAgentIds,
          terminalFeedbackId: feedback.feedbackId,
        },
      );
    }

    // Target-effect events are transient, while the projected world snapshot
    // retains terminal effects. If the runtime misses the event's recent-event
    // window, use the attributed snapshot state to close the attempt instead
    // of leaving the TaskGoal in waiting_engine_feedback forever.
    const snapshotAttempt = this.#snapshotTerminalAttempt(input.command, input.snapshot);
    if (snapshotAttempt) {
      const actualTargets = snapshotAttempt.actualTargetRefs.join(", ") || "none";
      const contributionTargetRefs = snapshotAttempt.result === "off_target"
        ? this.#opposingContributionTargets(snapshotAttempt.actualTargetRefs, input.snapshot)
        : [];
      const reason = snapshotAttempt.result === "off_target"
        ? contributionTargetRefs.length > 0
          ? `area effect contributed by disabling opposing target(s) ${contributionTargetRefs.join(", ")}; assigned target ${snapshotAttempt.expectedTargetRefs.join(", ")} remains unresolved`
          : `assigned weapon affected unexpected target(s) ${actualTargets}; expected ${snapshotAttempt.expectedTargetRefs.join(", ")}`
        : "assigned weapon ended without satisfying the target effect: lost";
      return this.#outcome(
        input,
        "replan_required",
        reason,
        snapshotAttempt.evidenceRefs,
        "replan",
        {
          attemptResult: snapshotAttempt.result,
          expectedTargetRefs: snapshotAttempt.expectedTargetRefs,
          actualTargetRefs: snapshotAttempt.actualTargetRefs,
          contributionTargetRefs,
          effectSourceAgentIds: snapshotAttempt.effectSourceAgentIds,
        },
      );
    }

    // The engine retains recycled weapons in the platform snapshot with an
    // explicit removed/invalid terminal state and reason. Consume that signal
    // immediately; platform absence remains a timeout-only compatibility path.
    const executorTerminal = this.#snapshotExecutorTerminalAttempt(input.command, input.snapshot);
    if (executorTerminal && input.command.projectileTerminalAtTick === undefined) {
      return this.#outcome(
        input,
        "replan_required",
        `assigned executor reached engine terminal state while expected target remained active: ${executorTerminal.reason}`,
        executorTerminal.evidenceRefs,
        "replan",
        {
          attemptResult: "lost",
          expectedTargetRefs: executorTerminal.expectedTargetRefs,
          actualTargetRefs: [],
          effectSourceAgentIds: executorTerminal.effectSourceAgentIds,
        },
      );
    }

    if (
      isPhysicalLaunchAction(input.command.actionKeyword) &&
      input.command.launchConfirmedAtTick !== undefined &&
      input.command.projectileTerminalAtTick === undefined
    ) {
      const elapsed = input.tickId - input.command.launchConfirmedAtTick;
      if (elapsed >= this.#config.asynchronousEffectTimeoutTicks) {
        return this.#outcome(
          input,
          "replan_required",
          `projectile terminal telemetry missing after ${this.#config.asynchronousEffectTimeoutTicks} tick(s)`,
          evidence.length > 0 ? evidence : [input.command.commandId],
          "replan",
          {
            attemptResult: "timeout",
            expectedTargetRefs: [...input.command.targetRefs],
            actualTargetRefs: [...(input.command.actualTargetRefs ?? [])],
            effectSourceAgentIds: [...(input.command.effectSourceAgentIds ?? [])],
          },
        );
      }
      return this.#outcome(
        input,
        "waiting",
        "physical launch confirmed; waiting for authoritative projectile terminal event",
        evidence.length > 0 ? evidence : [input.command.commandId],
        "wait",
      );
    }

    if (
      input.command.projectileTerminalAtTick !== undefined &&
      ["hit_intended", "area_effect"].includes(input.command.projectileOutcome ?? "")
    ) {
      const elapsed = input.tickId - input.command.projectileTerminalAtTick;
      if (elapsed < this.#config.projectileEffectReconciliationTicks) {
        return this.#outcome(
          input,
          "waiting",
          "projectile terminal received; reconciling authoritative target effect",
          evidence.length > 0 ? evidence : [input.command.commandId],
          "wait",
          {
            attemptResult: "hit_expected",
            expectedTargetRefs: [...input.command.targetRefs],
            actualTargetRefs: [...(input.command.actualTargetRefs ?? [])],
            effectSourceAgentIds: [...(input.command.effectSourceAgentIds ?? [])],
            terminalFeedbackId: input.command.terminalFeedbackId,
          },
        );
      }
      return this.#outcome(
        input,
        "replan_required",
        `projectile reported ${input.command.projectileOutcome} but target effect remained unresolved after ${this.#config.projectileEffectReconciliationTicks} reconciliation tick(s)`,
        evidence.length > 0 ? evidence : [input.command.commandId],
        "replan",
        {
          attemptResult: "miss",
          expectedTargetRefs: [...input.command.targetRefs],
          actualTargetRefs: [...(input.command.actualTargetRefs ?? [])],
          effectSourceAgentIds: [...(input.command.effectSourceAgentIds ?? [])],
          terminalFeedbackId: input.command.terminalFeedbackId,
        },
      );
    }

    const terminalMismatch = input.feedback.find((feedback) =>
      this.#feedbackLooksTerminal(feedback),
    );
    if (terminalMismatch) {
      if (!this.#hasAsynchronousSuccessCriteria(input.taskGoal)) {
        return this.#outcome(
          input,
          "replan_required",
          "engine feedback was terminal but did not satisfy success criteria",
          [terminalMismatch.feedbackId],
          "replan",
        );
      }
      if (
        this.#requiresTargetEffect(input.taskGoal) &&
        Number.isFinite(this.#config.asynchronousEffectTimeoutTicks) &&
        input.tickId - input.command.ack.receivedAtTick >= this.#config.asynchronousEffectTimeoutTicks
      ) {
        const manualRequired = input.manualReviewRequired === true;
        const executorLostAttempt = this.#snapshotExecutorLostAttempt(input.command, input.snapshot);
        if (executorLostAttempt) {
          return this.#outcome(
            input,
            manualRequired ? "manual_required" : "replan_required",
            `assigned executor disappeared while expected target remained active after ${this.#config.asynchronousEffectTimeoutTicks} tick(s): lost`,
            executorLostAttempt.evidenceRefs,
            manualRequired ? "manual_review" : "replan",
            {
              attemptResult: "lost",
              expectedTargetRefs: executorLostAttempt.expectedTargetRefs,
              actualTargetRefs: [],
              effectSourceAgentIds: executorLostAttempt.effectSourceAgentIds,
            },
          );
        }
        return this.#outcome(
          input,
          manualRequired ? "manual_required" : "replan_required",
          `engine completion feedback did not satisfy TaskGoal success criteria after ${this.#config.asynchronousEffectTimeoutTicks} tick(s)`,
          evidence.length > 0 ? evidence : [input.command.commandId],
          manualRequired ? "manual_review" : "replan",
        );
      }
      return this.#outcome(
        input,
        "waiting",
        input.temporalEvidence?.configured
          ? input.temporalEvidence.reason
          : "engine reported terminal success; waiting for asynchronous success criteria",
        evidence.length > 0 ? evidence : [input.command.commandId],
        "wait",
      );
    }

    const waitStartedAtTick = input.command.ack.receivedAtTick;
    if (input.tickId - waitStartedAtTick >= this.#config.feedbackTimeoutTicks) {
      const waitingForEvidence = input.feedback.length > 0;
      const manualRequired = input.manualReviewRequired === true;
      return this.#outcome(
        input,
        manualRequired ? "manual_required" : "replan_required",
        waitingForEvidence
          ? `engine completion feedback did not satisfy TaskGoal success criteria after ${this.#config.feedbackTimeoutTicks} tick(s)`
          : `no engine feedback after ${this.#config.feedbackTimeoutTicks} tick(s)`,
        evidence.length > 0 ? evidence : [input.command.commandId],
        manualRequired ? "manual_review" : "replan",
      );
    }

    return this.#outcome(
      input,
      "waiting",
      input.temporalEvidence?.configured
        ? input.temporalEvidence.reason
        : "waiting for engine execution feedback",
      input.temporalEvidence?.configured ? input.temporalEvidence.evidenceRefs : evidence,
      "wait",
    );
  }

  #successCriteriaSatisfied(
    taskGoal: TaskGoal,
    command: CommandLedgerEntry,
    feedback: EngineFeedback[],
    snapshot: RuntimeSnapshot | undefined,
    temporalEvidence: TemporalEvidenceObservation | undefined,
  ): boolean {
    const criteria = taskGoal.successCriteria;
    if (Object.keys(criteria).length === 0) {
      return feedback.some((entry) => this.#feedbackIndicatesSuccess(entry));
    }

    let evaluatedCriterion = false;

    const temporalRule = temporalEvidenceRuleFromCriteria(criteria);
    if (temporalRule) {
      evaluatedCriterion = true;
      if (!temporalEvidence?.satisfied) return false;
    }

    const expectedEventTypes = this.#stringArray(
      criteria.events ?? criteria.eventTypes ?? criteria.anyEventType,
    );
    if (expectedEventTypes.length > 0) {
      evaluatedCriterion = true;
      if (!feedback.some((entry) =>
        expectedEventTypes.some((expected) => this.#candidateStrings(entry).includes(expected)),
      )) return false;
    }

    const expectedEventType = this.#stringValue(
      criteria.eventType ?? criteria.event_type,
    );
    if (expectedEventType) {
      evaluatedCriterion = true;
      if (!feedback.some((entry) =>
        this.#candidateStrings(entry).includes(expectedEventType),
      )) return false;
    }

    const expectedStatus = this.#stringValue(criteria.status ?? criteria.result);
    if (expectedStatus) {
      evaluatedCriterion = true;
      if (!feedback.some((entry) =>
        this.#candidateStrings(entry).includes(expectedStatus),
      )) return false;
    }

    const expectedTargetId = this.#stringValue(criteria.targetId ?? criteria.target_id);
    const expectedTargetStatus = this.#stringValue(
      criteria.targetStatus ?? criteria.target_status,
    );
    if (expectedTargetId && expectedTargetStatus && snapshot) {
      evaluatedCriterion = true;
      if (!snapshot.targets.some((target) => {
        const targetId = this.#stringValue(target.targetId ?? target.id);
        const status = this.#stringValue(target.status ?? target.state ?? target.result);
        return targetId === expectedTargetId && status === expectedTargetStatus;
      })) return false;
    }

    const acceptedTargetEffects = this.#stringArray(criteria.acceptedTargetEffects)
      .map((effect) => this.#normalizeEffect(effect));
    let attributedTargetEffectSatisfied = false;
    if (expectedTargetId && acceptedTargetEffects.length > 0) {
      evaluatedCriterion = true;
      attributedTargetEffectSatisfied = this.#targetEffectSatisfied(
        expectedTargetId,
        acceptedTargetEffects,
        feedback,
        snapshot,
        command,
      );
      if (!attributedTargetEffectSatisfied) return false;
    }

    const requiredPlatformEffects = this.#stringArray(criteria.requiredPlatformEffects);
    if (requiredPlatformEffects.length > 0) {
      evaluatedCriterion = true;
      const targetEffectProvesOneShotDetach = attributedTargetEffectSatisfied &&
        requiredPlatformEffects.every((effect) => this.#normalizeEffect(effect) === "detached");
      if (
        !targetEffectProvesOneShotDetach &&
        (!snapshot || !requiredPlatformEffects.every((effect) =>
          this.#platformEffectSatisfied(effect, taskGoal, criteria, snapshot)
        ))
      ) return false;
    }

    if (evaluatedCriterion) return true;
    return feedback.some((entry) => this.#feedbackIndicatesSuccess(entry));
  }

  #hasAsynchronousSuccessCriteria(taskGoal: TaskGoal): boolean {
    return Boolean(temporalEvidenceRuleFromCriteria(taskGoal.successCriteria)) ||
      this.#stringArray(taskGoal.successCriteria.requiredPlatformEffects).length > 0 ||
      this.#requiresTargetEffect(taskGoal);
  }

  #requiresTargetEffect(taskGoal: TaskGoal): boolean {
    return Boolean(
      this.#stringValue(taskGoal.successCriteria.targetId ?? taskGoal.successCriteria.target_id) &&
      this.#stringArray(taskGoal.successCriteria.acceptedTargetEffects).length > 0,
    );
  }

  #targetEffectSatisfied(
    targetId: string,
    acceptedEffects: string[],
    feedback: EngineFeedback[],
    snapshot?: RuntimeSnapshot,
    command?: CommandLedgerEntry,
  ): boolean {
    const resourceIds = command?.resourceIds ?? [];
    const snapshotSatisfied = snapshot?.targets.some((target) => {
      if (
        this.#stringValue(target.targetId ?? target.id ?? target.canonicalTargetId) !== targetId
      ) return false;
      const effects = [
        target.effectState,
        target.effect,
        target.status,
        target.state,
        target.result,
      ].map((value) => this.#stringValue(value))
        .filter((value): value is string => Boolean(value))
        .map((value) => this.#normalizeEffect(value));
      const effectSource = this.#stringValue(target.effectSourceAgentId);
      const sourceMatches = !effectSource || resourceIds.length === 0 ||
        resourceIds.some((resourceId) => this.#sameResource(resourceId, effectSource));
      return sourceMatches && effects.some((effect) => this.#effectAccepted(effect, acceptedEffects));
    });
    if (snapshotSatisfied) return true;
    return feedback.some((entry) => {
      const payload = entry.payload;
      const eventEvidence = this.#recordValue(payload.evidence);
      const feedbackTargetId = this.#stringValue(
        payload.targetId ?? payload.target_id ?? payload.entityId ?? payload.entity_id ??
        eventEvidence.targetId ?? eventEvidence.actualTargetId,
      );
      if (feedbackTargetId !== targetId) return false;
      const effectSources = feedbackEffectSourceAgentIds(entry);
      if (
        effectSources.length > 0 &&
        resourceIds.length > 0 &&
        !effectSources.some((source) => resourceIds.some((resourceId) => this.#sameResource(resourceId, source)))
      ) return false;
      return [
        payload.effectState,
        payload.effect,
        payload.targetEffect,
        payload.status,
        payload.state,
        payload.result,
        payload.eventType,
        payload.type,
        eventEvidence.effectState,
        eventEvidence.effect,
        eventEvidence.status,
        eventEvidence.result,
        eventEvidence.kind,
      ].map((value) => this.#stringValue(value))
        .filter((value): value is string => Boolean(value))
        .map((value) => this.#normalizeEffect(value))
        .some((effect) => this.#effectAccepted(effect, acceptedEffects));
    });
  }

  #externallySatisfiedTargetObjective(
    taskGoal: TaskGoal,
    command: CommandLedgerEntry,
    feedback: EngineFeedback[],
    snapshot?: RuntimeSnapshot,
  ): {
    targetRefs: string[];
    effectSourceAgentIds: string[];
    evidenceRefs: string[];
    terminalFeedbackId?: string;
  } | undefined {
    const targetId = this.#stringValue(taskGoal.successCriteria.targetId ?? taskGoal.successCriteria.target_id);
    const acceptedEffects = this.#stringArray(taskGoal.successCriteria.acceptedTargetEffects)
      .map((effect) => this.#normalizeEffect(effect));
    if (!targetId || acceptedEffects.length === 0) return undefined;
    const resourceMatches = (source: string) =>
      command.resourceIds.some((resourceId) => this.#sameResource(resourceId, source));

    for (const entry of feedback) {
      const classification = classifyStrikeAttemptFeedback(entry, command);
      if (classification?.result !== "objective_satisfied_external") continue;
      const sourceIds = classification.effectSourceAgentIds.filter((source) => !resourceMatches(source));
      if (sourceIds.length === 0) continue;
      return {
        targetRefs: [targetId],
        effectSourceAgentIds: sourceIds,
        evidenceRefs: [entry.feedbackId],
        terminalFeedbackId: entry.feedbackId,
      };
    }

    const target = snapshot?.targets.find((candidate) =>
      this.#stringValue(candidate.targetId ?? candidate.id ?? candidate.canonicalTargetId) === targetId
    );
    if (!target) return undefined;
    const effectSource = this.#stringValue(target.effectSourceAgentId ?? target.effect_source_agent_id);
    if (!effectSource || resourceMatches(effectSource)) return undefined;
    const effects = [target.effectState, target.effect, target.status, target.state, target.result]
      .map((value) => this.#stringValue(value))
      .filter((value): value is string => Boolean(value))
      .map((value) => this.#normalizeEffect(value));
    if (!effects.some((effect) => this.#effectAccepted(effect, acceptedEffects))) return undefined;
    return {
      targetRefs: [targetId],
      effectSourceAgentIds: [effectSource],
      evidenceRefs: [`snapshot:${snapshot?.snapshotRef ?? "unversioned"}:target:${targetId}`],
    };
  }

  #effectAccepted(effect: string, acceptedEffects: string[]): boolean {
    return acceptedEffects.some((accepted) =>
      effect === accepted ||
      effect === `target_${accepted}` ||
      effect === `effect_${accepted}` ||
      effect.endsWith(`_${accepted}`)
    );
  }

  #normalizeEffect(value: string): string {
    return value.trim().toLowerCase().replace(/[\s-]+/g, "_");
  }

  #platformEffectSatisfied(
    effect: string,
    taskGoal: TaskGoal,
    criteria: Record<string, unknown>,
    snapshot: RuntimeSnapshot,
  ): boolean {
    const normalizedEffect = effect.trim().toLowerCase();
    const resourceId = this.#stringValue(criteria.effectResourceId) ??
      this.#stringValue(taskGoal.executorParams.agentId) ??
      this.#stringValue(taskGoal.executorParams.payloadId) ??
      this.#agentIdFromExecutorId(taskGoal.executorId);
    if (!resourceId) return false;
    const platform = snapshot.platforms.find((item) =>
      this.#stringValue(item.agentId ?? item.id) === resourceId
    );
    if (!platform) return false;

    if (normalizedEffect === "arrived") {
      const current = this.#recordValue(platform.position ?? platform.location);
      const arrival = this.#recordValue(criteria.arrivalLocation ?? criteria.destination);
      const lon = this.#numberValue(current.lon ?? current.longitude);
      const lat = this.#numberValue(current.lat ?? current.latitude);
      const hgt = this.#numberValue(current.hgt ?? current.alt ?? current.altitude ?? current.height);
      const targetLon = this.#numberValue(arrival.lon ?? arrival.longitude);
      const targetLat = this.#numberValue(arrival.lat ?? arrival.latitude);
      const targetHgt = this.#numberValue(arrival.hgt ?? arrival.alt ?? arrival.altitude ?? arrival.height);
      if (
        lon === undefined || lat === undefined || hgt === undefined ||
        targetLon === undefined || targetLat === undefined || targetHgt === undefined ||
        !isUsableGeographicCoordinate(lon, lat) ||
        !isUsableGeographicCoordinate(targetLon, targetLat)
      ) return false;
      const horizontalTolerance = this.#numberValue(criteria.horizontalToleranceMeters) ?? 1_000;
      const altitudeTolerance = this.#numberValue(criteria.altitudeToleranceMeters) ?? 500;
      return geographicDistanceMeters(
        { lon, lat },
        { lon: targetLon, lat: targetLat },
      ) <= horizontalTolerance && Math.abs(hgt - targetHgt) <= altitudeTolerance;
    }

    if (normalizedEffect !== "detached") return false;

    const asmParentPath = this.#stringValue(platform.asmParentPath);
    if (asmParentPath) {
      const path = asmParentPath.split("/").filter(Boolean);
      return path.length === 1 && path[0] === resourceId;
    }
    if (Object.prototype.hasOwnProperty.call(platform, "parentAgentId")) {
      const parentAgentId = this.#stringValue(platform.parentAgentId);
      return !parentAgentId || parentAgentId === resourceId;
    }
    return false;
  }

  #agentIdFromExecutorId(executorId: string): string | undefined {
    const match = /^exec\.agent\.([^.]+)\./.exec(executorId);
    return match?.[1];
  }

  #feedbackIndicatesSuccess(feedback: EngineFeedback): boolean {
    const values = this.#candidateStrings(feedback)
      .map((value) => value.toLowerCase());
    return values.some((value) =>
      ["success", "succeeded", "completed", "complete", "hit", "destroyed", "applied"].includes(value),
    );
  }

  #feedbackIndicatesFailure(feedback: EngineFeedback): boolean {
    const values = this.#candidateStrings(feedback)
      .map((value) => value.toLowerCase());
    return values.some((value) =>
      ["failed", "failure", "error", "rejected", "timeout", "aborted"].includes(value),
    );
  }

  #feedbackConfirmsLaunch(feedback: EngineFeedback): boolean {
    if (feedback.type.trim().toLowerCase() === "launch_started") return true;
    const evidence = this.#recordValue(feedback.payload.evidence);
    return this.#stringValue(evidence.kind)?.toLowerCase() === "launch_started";
  }

  #feedbackErrorCode(feedback: EngineFeedback): string | undefined {
    const error = this.#recordValue(feedback.payload.error);
    return this.#stringValue(error.code)?.toLowerCase();
  }

  #feedbackLooksTerminal(feedback: EngineFeedback): boolean {
    const values = this.#candidateStrings(feedback)
      .map((value) => value.toLowerCase());
    return values.some((value) =>
      [
        "done",
        "complete",
        "completed",
        "succeeded",
        "success",
        "failed",
        "failure",
        "terminal",
      ].includes(value),
    );
  }

  #candidateStrings(feedback: EngineFeedback): string[] {
    const payload = feedback.payload;
    const evidence = this.#recordValue(payload.evidence);
    return [
      feedback.type,
      this.#stringValue(payload.type),
      this.#stringValue(payload.eventType),
      this.#stringValue(payload.event_type),
      this.#stringValue(payload.status),
      this.#stringValue(payload.result),
      this.#stringValue(payload.outcome),
      this.#stringValue(payload.reason),
      this.#stringValue(evidence.kind),
      this.#stringValue(evidence.outcome),
      this.#stringValue(evidence.effectState),
      this.#stringValue(evidence.effectReason),
      this.#stringValue(evidence.terminalReason),
    ].filter((value): value is string => Boolean(value));
  }

  #evidenceRefs(feedback: EngineFeedback[]): string[] {
    return Array.from(new Set(feedback.map((entry) => entry.feedbackId)));
  }

  #outcome(
    input: PlatformOutcomeEvaluationInput,
    result: PlatformOutcome["result"],
    reason: string,
    evidenceRefs: string[],
    nextAction: PlatformOutcome["nextAction"],
    details: Pick<PlatformOutcome,
      "attemptResult" | "expectedTargetRefs" | "actualTargetRefs" |
      "contributionTargetRefs" | "effectSourceAgentIds" | "terminalFeedbackId"
    > = {},
  ): PlatformOutcome {
    return {
      outcomeId: `outcome_${input.command.commandId}_${input.tickId}`,
      taskGoalId: input.taskGoal.taskGoalId,
      commandId: input.command.commandId,
      result,
      reason,
      evidenceRefs,
      nextAction,
      ...details,
      evaluatedAtTick: input.tickId,
    };
  }

  #successAttemptDetails(
    command: CommandLedgerEntry,
    feedback: EngineFeedback[],
  ): Pick<PlatformOutcome,
    "attemptResult" | "expectedTargetRefs" | "actualTargetRefs" |
    "contributionTargetRefs" | "effectSourceAgentIds" | "terminalFeedbackId"
  > {
    const classified = feedback
      .map((entry) => ({ entry, classification: classifyStrikeAttemptFeedback(entry, command) }))
      .find(({ classification }) =>
        classification?.result === "hit_expected" ||
        classification?.result === "objective_satisfied_external"
      );
    if (!classified?.classification) return {};
    return {
      attemptResult: classified.classification.result,
      expectedTargetRefs: classified.classification.expectedTargetRefs,
      actualTargetRefs: classified.classification.actualTargetRefs,
      effectSourceAgentIds: classified.classification.effectSourceAgentIds,
      terminalFeedbackId: classified.entry.feedbackId,
    };
  }

  #opposingContributionTargets(
    targetIds: string[],
    snapshot?: RuntimeSnapshot,
    feedback?: EngineFeedback,
  ): string[] {
    const feedbackAffiliation = this.#normalizeEffect(this.#stringValue(
      feedback?.payload.affiliation ?? feedback?.payload.targetAffiliation,
    ) ?? "");
    return Array.from(new Set(targetIds.filter((targetId) => {
      const target = snapshot?.targets.find((candidate) =>
        this.#stringValue(candidate.targetId ?? candidate.id ?? candidate.canonicalTargetId) === targetId
      );
      const affiliation = this.#normalizeEffect(this.#stringValue(
        target?.affiliation ?? target?.side ?? target?.relation,
      ) ?? feedbackAffiliation);
      return ["opposing", "enemy", "hostile"].includes(affiliation);
    })));
  }

  #snapshotTerminalAttempt(
    command: CommandLedgerEntry,
    snapshot?: RuntimeSnapshot,
  ): {
    result: "off_target" | "lost";
    expectedTargetRefs: string[];
    actualTargetRefs: string[];
    effectSourceAgentIds: string[];
    evidenceRefs: string[];
  } | undefined {
    if (!snapshot || command.targetRefs.length === 0 || command.resourceIds.length === 0) return undefined;
    const idOf = (target: Record<string, unknown>) => this.#stringValue(
      target.targetId ?? target.id ?? target.canonicalTargetId,
    );
    const isTerminal = (target: Record<string, unknown>) => [
      target.effectState,
      target.effect,
      target.eventType,
      target.eventTypeName,
    ].map((value) => this.#stringValue(value))
      .filter((value): value is string => Boolean(value))
      .map((value) => this.#normalizeEffect(value))
      .some((value) => [
        "destroyed", "disabled", "invalid",
        "target_destroyed", "target_disabled", "target_invalid",
      ].includes(value));
    const sourceOf = (target: Record<string, unknown>) => this.#stringValue(
      target.effectSourceAgentId ?? target.effect_source_agent_id,
    );
    const resourceMatches = (value: string | undefined) => Boolean(value) &&
      command.resourceIds.some((resourceId) => this.#sameResource(resourceId, value!));
    const resourceTerminals = snapshot.targets.filter((target) => {
      const id = idOf(target);
      return Boolean(id) && isTerminal(target) && resourceMatches(id);
    });
    if (resourceTerminals.length === 0) return undefined;

    const actualTargetRefs = Array.from(new Set(snapshot.targets
      .filter((target) => isTerminal(target) && resourceMatches(sourceOf(target)))
      .map(idOf)
      .filter((id): id is string => Boolean(id))
      .filter((id) => !command.resourceIds.some((resourceId) => this.#sameResource(resourceId, id)))
      .filter((id) => !command.targetRefs.includes(id))));
    const effectSourceAgentIds = Array.from(new Set(snapshot.targets
      .filter((target) => actualTargetRefs.includes(idOf(target) ?? ""))
      .map(sourceOf)
      .filter((id): id is string => Boolean(id))));
    const lostResourceRefs = Array.from(new Set(resourceTerminals
      .map(idOf)
      .filter((id): id is string => Boolean(id))));
    const result = actualTargetRefs.length > 0 ? "off_target" : "lost";
    const evidenceIds = result === "off_target" ? actualTargetRefs : lostResourceRefs;
    return {
      result,
      expectedTargetRefs: [...command.targetRefs],
      actualTargetRefs: result === "off_target" ? actualTargetRefs : lostResourceRefs,
      effectSourceAgentIds: effectSourceAgentIds.length > 0
        ? effectSourceAgentIds
        : command.resourceIds.map((id) => id.replace(/^agent:/, "")),
      evidenceRefs: evidenceIds.map((id) => `snapshot:${snapshot.snapshotRef ?? "unversioned"}:target:${id}`),
    };
  }

  #snapshotExecutorLostAttempt(
    command: CommandLedgerEntry,
    snapshot?: RuntimeSnapshot,
  ): {
    expectedTargetRefs: string[];
    effectSourceAgentIds: string[];
    evidenceRefs: string[];
  } | undefined {
    if (!snapshot || command.targetRefs.length === 0) return undefined;
    const normalizeResource = (value: string) => value
      .replace(/^agent:/, "")
      .replace(/^exec\.agent\./, "")
      .split(/[.:]/)[0];
    const executorRefs = Array.from(new Set(command.resourceIds
      .filter((resourceId) => !resourceId.startsWith("target:"))
      .map(normalizeResource)
      .filter((resourceId) => resourceId.length > 0 && !command.targetRefs.includes(resourceId))));
    if (executorRefs.length === 0) return undefined;

    const platformIds = new Set(snapshot.platforms.flatMap((platform) => [
      platform.id,
      platform.agentId,
      platform.engineAgentId,
      platform.runtimeAgentId,
    ]).map((value) => this.#stringValue(value)).filter((value): value is string => Boolean(value)));
    if (executorRefs.some((resourceId) => platformIds.has(resourceId))) return undefined;

    const targetRecords = [...snapshot.targets, ...snapshot.tracks];
    const terminalStates = new Set([
      "terminal", "removed", "destroyed", "disabled", "invalid", "dead", "inactive",
      "target_removed", "target_destroyed", "target_disabled", "target_invalid",
    ]);
    const activeTargetRefs = command.targetRefs.filter((targetRef) => targetRecords.some((record) => {
      const identifiers = [
        record.targetId,
        record.entityId,
        record.canonicalTargetId,
        record.semanticId,
        record.id,
      ].map((value) => this.#stringValue(value)).filter((value): value is string => Boolean(value));
      if (!identifiers.includes(targetRef)) return false;
      const states = [
        record.discoveryStatus,
        record.engineStatus,
        record.effectState,
        record.effect,
        record.status,
        record.state,
        record.eventType,
        record.type,
      ].map((value) => this.#stringValue(value))
        .filter((value): value is string => Boolean(value))
        .map((value) => this.#normalizeEffect(value));
      return !states.some((state) => terminalStates.has(state));
    }));
    if (activeTargetRefs.length === 0) return undefined;

    const snapshotRef = snapshot.snapshotRef ?? "unversioned";
    return {
      expectedTargetRefs: [...command.targetRefs],
      effectSourceAgentIds: executorRefs,
      evidenceRefs: [
        ...executorRefs.map((id) => `snapshot:${snapshotRef}:executor:${id}:absent`),
        ...activeTargetRefs.map((id) => `snapshot:${snapshotRef}:target:${id}:active`),
      ],
    };
  }

  #snapshotExecutorTerminalAttempt(
    command: CommandLedgerEntry,
    snapshot?: RuntimeSnapshot,
  ): {
    expectedTargetRefs: string[];
    effectSourceAgentIds: string[];
    evidenceRefs: string[];
    reason: string;
  } | undefined {
    if (!snapshot || command.targetRefs.length === 0) return undefined;
    const executorRefs = Array.from(new Set(command.resourceIds
      .filter((resourceId) => !resourceId.startsWith("target:"))
      .map((resourceId) => resourceId
        .replace(/^agent:/, "")
        .replace(/^exec\.agent\./, "")
        .split(/[.:]/)[0])
      .filter((resourceId) => resourceId.length > 0 && !command.targetRefs.includes(resourceId))));
    if (executorRefs.length === 0) return undefined;

    const targetStillActive = command.targetRefs.some((targetRef) =>
      [...snapshot.targets, ...snapshot.tracks].some((record) => {
        const identifiers = [
          record.targetId,
          record.entityId,
          record.canonicalTargetId,
          record.semanticId,
          record.id,
        ].map((value) => this.#stringValue(value)).filter((value): value is string => Boolean(value));
        if (!identifiers.includes(targetRef)) return false;
        const terminal = [
          record.discoveryStatus,
          record.engineStatus,
          record.effectState,
          record.effect,
          record.status,
          record.state,
        ].map((value) => this.#normalizeEffect(this.#stringValue(value) ?? ""))
          .some((value) => ["terminal", "removed", "destroyed", "disabled", "invalid", "dead"].includes(value));
        return !terminal;
      })
    );
    if (!targetStillActive) return undefined;

    const terminalValues = new Set([
      "terminal", "removed", "destroyed", "disabled", "invalid", "dead", "inactive",
      "expired", "self_destructed", "self_destruct", "out_of_fuel", "intercepted",
    ]);
    const terminalPlatform = snapshot.platforms.find((platform) => {
      const identifiers = [
        platform.id,
        platform.agentId,
        platform.engineAgentId,
        platform.runtimeAgentId,
      ].map((value) => this.#stringValue(value)).filter((value): value is string => Boolean(value));
      if (!identifiers.some((id) => executorRefs.some((ref) => this.#sameResource(ref, id)))) return false;
      return [
        platform.status,
        platform.state,
        platform.engineStatus,
        platform.effectState,
        platform.effect,
      ].map((value) => this.#normalizeEffect(this.#stringValue(value) ?? ""))
        .some((value) => terminalValues.has(value));
    });
    if (!terminalPlatform) return undefined;

    const platformId = this.#stringValue(
      terminalPlatform.id ?? terminalPlatform.agentId ?? terminalPlatform.engineAgentId,
    ) ?? executorRefs[0]!;
    const reason = this.#stringValue(
      terminalPlatform.effectReason ?? terminalPlatform.reason ?? terminalPlatform.effectState ??
        terminalPlatform.status ?? terminalPlatform.state,
    ) ?? "engine_terminal";
    return {
      expectedTargetRefs: [...command.targetRefs],
      effectSourceAgentIds: [platformId],
      evidenceRefs: [`snapshot:${snapshot.snapshotRef ?? "unversioned"}:executor:${platformId}:${reason}`],
      reason,
    };
  }

  #sameResource(left: string, right: string): boolean {
    const normalize = (value: string) => value
      .replace(/^agent:/, "")
      .replace(/^exec\.agent\./, "")
      .split(/[.:]/)[0];
    return normalize(left) === normalize(right);
  }

  #stringValue(value: unknown): string | undefined {
    return typeof value === "string" && value.trim().length > 0
      ? value.trim()
      : undefined;
  }

  #stringArray(value: unknown): string[] {
    if (Array.isArray(value)) {
      return value.filter((entry): entry is string =>
        typeof entry === "string" && entry.trim().length > 0,
      );
    }
    const single = this.#stringValue(value);
    return single ? [single] : [];
  }

  #recordValue(value: unknown): Record<string, unknown> {
    return value && typeof value === "object" && !Array.isArray(value)
      ? value as Record<string, unknown>
      : {};
  }

  #numberValue(value: unknown): number | undefined {
    const parsed = typeof value === "number" ? value : Number(value);
    return Number.isFinite(parsed) ? parsed : undefined;
  }
}
