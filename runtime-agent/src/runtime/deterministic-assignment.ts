import { z } from "zod";

import type { AgentRunRecord } from "../agents/agent-run-record.js";
import type { LoadedScenario } from "../schemas/runtime.js";
import { authorityLevelSchema } from "../agents/agent-contract.js";
import { domainSection } from "./domain-config.js";
import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import {
  geographicBearingDegrees,
  geographicDistanceMeters,
  isUsableGeographicCoordinate,
} from "./geospatial.js";
import { taskGoalStateSchema, type TaskGoal, type TaskGoalPatch } from "./task-goal-types.js";

const entitySelectorSchema = z.object({
  collection: z.enum(["platforms", "resourceState"]).default("platforms"),
  idFields: z.array(z.string().min(1)).min(1).default(["agentId", "id"]),
  locationFields: z.array(z.string().min(1)).min(1).default(["position", "location"]),
  statusFields: z.array(z.string().min(1)).default(["status", "state"]),
  availableValues: z.array(z.string().min(1)).default(["active", "available", "ready"]),
  statusAliases: z.record(z.string(), z.string().min(1)).default({}),
  matchFields: z.array(z.string().min(1)).min(1).default([
    "label",
    "type",
    "resourceType",
    "agentType",
    "payloadType",
    "entitySignature",
    "agentKeyword",
  ]),
  includesAny: z.array(z.string().min(1)).min(1),
  executorAction: z.string().min(1),
  executorInstanceFields: z.array(z.string().min(1)).default([
    "instanceSelector.instanceId",
    "agentInstanceId",
    "agentId",
  ]),
  usageParamKeys: z.array(z.string().min(1)).min(1),
});

const deterministicAssignmentPolicySchema = z.object({
  id: z.string().min(1),
  match: z.object({
    agentIds: z.array(z.string().min(1)).min(1),
  }),
  target: z.object({
    collection: z.enum(["targets", "tracks", "platforms"]).default("targets"),
    idFields: z.array(z.string().min(1)).min(1),
    referenceFields: z.array(z.string().min(1)).min(1),
    locationFields: z.array(z.string().min(1)).min(1).default(["location", "position"]),
    matchFields: z.array(z.string().min(1)).min(1),
    includesAny: z.array(z.string().min(1)).min(1),
    observerFields: z.array(z.string().min(1)).default([]),
    removalEventTypes: z.array(z.string().min(1)).default([]),
  }),
  prerequisite: z.object({
    goalIdPrefixes: z.array(z.string().min(1)).default([]),
    ownerAgentIds: z.array(z.string().min(1)).default([]),
    invalidStates: z.array(taskGoalStateSchema).default([
      "cancelled",
      "failed",
      "blocked",
      "manual_required",
      "replan_required",
      "escalated",
    ]),
    observerRequired: z.boolean().default(false),
    evidence: z.object({
      eventTypes: z.array(z.string().min(1)).min(1),
      targetFields: z.array(z.string().min(1)).min(1),
      sourceFields: z.array(z.string().min(1)).default([]),
      sourceBinding: z.enum(["observer", "primary"]).default("observer"),
      minCount: z.number().int().positive().default(1),
      distinctTicks: z.boolean().default(false),
      afterGoalCreated: z.boolean().default(true),
    }),
  }).optional(),
  resources: z.object({
    primary: entitySelectorSchema,
    secondary: entitySelectorSchema.optional(),
    pairing: z.object({
      secondaryLinkFields: z.array(z.string().min(1)).default([]),
      maxDistanceMeters: z.number().positive().default(50),
    }).default({ secondaryLinkFields: [], maxDistanceMeters: 50 }),
  }),
  concurrency: z.object({
    blockingGoalIdPrefixes: z.array(z.string().min(1)).default([]),
    blockingActions: z.array(z.string().min(1)).default([]),
    blockingStates: z.array(taskGoalStateSchema).default([
      "proposed",
      "validating",
      "validated",
      "dispatch_planned",
      "waiting_approval",
      "ready_to_dispatch",
      "waiting_engine_ack",
      "waiting_launch_confirmation",
      "waiting_projectile_outcome",
      "waiting_engine_feedback",
      "feedback_received",
      "outcome_evaluated",
      "manual_required",
      "queued",
      "assigned",
      "executing",
      "blocked",
      "replanning",
      "replan_required",
      "escalated",
    ]),
    reusableResourceStates: z.array(taskGoalStateSchema).default(["cancelled"]),
  }).default({
    blockingGoalIdPrefixes: [],
    blockingActions: [],
    blockingStates: [],
    reusableResourceStates: ["cancelled"],
  }),
  taskGoal: z.object({
    idTemplate: z.string().min(1),
    acceptPatchIdPrefixes: z.array(z.string().min(1)).min(1),
    objectiveTemplate: z.string().min(1),
    reasonTemplate: z.string().min(1),
    ownerAgentId: z.string().min(1).optional(),
    group: z.string().min(1).optional(),
    authorityLevel: authorityLevelSchema.default("coordinator"),
    executorFrom: z.enum(["primary", "secondary"]).default("primary"),
    executorParams: z.record(z.string(), z.unknown()),
    preconditions: z.record(z.string(), z.unknown()).default({}),
    successCriteria: z.record(z.string(), z.unknown()).default({}),
    dependsOnPrerequisite: z.boolean().default(true),
    priority: z.number().int().default(50),
  }),
});

const taskGoalCleanupRuleSchema = z.object({
  id: z.string().min(1),
  ownerAgentIds: z.array(z.string().min(1)).default([]),
  taskGoalIdPrefixes: z.array(z.string().min(1)).default([]),
  reason: z.string().min(1),
});

export type DeterministicAssignmentPolicy = z.infer<typeof deterministicAssignmentPolicySchema>;
export type TaskGoalCleanupRule = z.infer<typeof taskGoalCleanupRuleSchema>;

export type ResourceSelectionDiagnostics = {
  collection: string;
  totalEntities: number;
  selectorMatched: number;
  statusRejected: number;
  missingId: number;
  missingLocation: number;
  executorMissing: number;
  alreadyUsed: number;
  eligible: number;
  observedStatuses: Record<string, number>;
  availableValues: string[];
};

export type AssignmentResourceDiagnostics = {
  primary: ResourceSelectionDiagnostics;
  secondary?: ResourceSelectionDiagnostics;
};

export function loadTaskGoalAutomationConfig(scenario: LoadedScenario): {
  assignmentPolicies: DeterministicAssignmentPolicy[];
  cleanupRules: TaskGoalCleanupRule[];
} {
  const taskGoal = domainSection(scenario, "taskGoal");
  return {
    assignmentPolicies: z.array(deterministicAssignmentPolicySchema)
      .parse(taskGoal.assignmentPolicies ?? []),
    cleanupRules: z.array(taskGoalCleanupRuleSchema).parse(taskGoal.cleanupRules ?? []),
  };
}

export type DeterministicAssignmentDecision =
  | {
      status: "not_applicable" | "unavailable";
      reason: string;
      policyId?: string;
      targetId?: string;
      resourceDiagnostics?: AssignmentResourceDiagnostics;
    }
  | {
      status: "eligible";
      reason: string;
      policyId: string;
      targetId: string;
      resourceIds: { primary: string; secondary?: string };
      taskGoalPatch: TaskGoalPatch;
      acceptPatchIdPrefixes: string[];
      resourceDiagnostics: AssignmentResourceDiagnostics;
    };

type Location = { lon: number; lat: number; hgt?: number };

type ResourceCandidate = {
  id: string;
  location: Location;
  entity: Record<string, unknown>;
  executor: ExecutorCatalogEntry;
};

export function buildDeterministicAssignment(input: {
  policies: DeterministicAssignmentPolicy[];
  agentId: string;
  agentRunId: string;
  trigger: AgentRunRecord["trigger"];
  worldStateSummary?: Record<string, unknown>;
  recentEvents?: Array<Record<string, unknown>>;
  taskGoals: TaskGoal[];
  executors: ExecutorCatalogEntry[];
}): DeterministicAssignmentDecision {
  const policy = input.policies.find((entry) => entry.match.agentIds.includes(input.agentId));
  if (!policy) {
    return { status: "not_applicable", reason: "no deterministic assignment policy matches this agent" };
  }
  const world = input.worldStateSummary;
  if (!world) {
    return { status: "unavailable", policyId: policy.id, reason: "world state is unavailable" };
  }
  const events = input.recentEvents ?? [];
  const target = findTriggeredTarget(world, events, input.trigger, policy);
  if (!target) {
    return { status: "unavailable", policyId: policy.id, reason: "trigger does not resolve to a configured target" };
  }
  const targetId = firstPathString(target, policy.target.idFields);
  const targetLocation = latestEventLocation(events, targetId, policy.target.referenceFields) ??
    firstLocation(target, policy.target.locationFields);
  if (!targetId || !targetLocation) {
    return {
      status: "unavailable",
      policyId: policy.id,
      targetId,
      reason: "configured target identity or location is invalid",
    };
  }
  if (latestRemovalIsNewer(events, targetId, policy)) {
    return {
      status: "unavailable",
      policyId: policy.id,
      targetId,
      reason: "latest configured target evidence is removal",
    };
  }

  const evidenceSourceBinding = policy.prerequisite?.evidence.sourceBinding ?? "observer";
  const observerId = evidenceSourceBinding === "observer"
    ? firstPathString(target, policy.target.observerFields) ??
      firstEventField(events, policy.prerequisite?.evidence.sourceFields ?? [], targetId)
    : undefined;
  const prerequisite = policy.prerequisite && evidenceSourceBinding === "observer"
    ? findPrerequisite(input.taskGoals, targetId, observerId, policy)
    : undefined;
  if (policy.prerequisite && evidenceSourceBinding === "observer") {
    if (
      (policy.prerequisite.observerRequired && !observerId) ||
      !prerequisite ||
      policy.prerequisite.invalidStates.includes(prerequisite.state)
    ) {
      return {
        status: "unavailable",
        policyId: policy.id,
        targetId,
        reason: "configured prerequisite intent is not established",
      };
    }
    if (evidenceCount(events, targetId, observerId, prerequisite, policy) < policy.prerequisite.evidence.minCount) {
      return {
        status: "unavailable",
        policyId: policy.id,
        targetId,
        reason: "configured post-prerequisite evidence threshold is not met",
      };
    }
  }

  if (hasBlockingAssignment(input.taskGoals, targetId, policy)) {
    return {
      status: "unavailable",
      policyId: policy.id,
      targetId,
      reason: "a configured assignment goal is already active for this target",
    };
  }

  const primaryUsed = usedResourceIds(
    input.taskGoals,
    policy.resources.primary.usageParamKeys,
    policy.concurrency.reusableResourceStates,
  );
  const primarySelection = resourceCandidates(
    world,
    policy.resources.primary,
    input.executors,
    primaryUsed,
  );
  const primary = primarySelection.candidates.sort((left, right) =>
    distanceMeters(left.location, targetLocation) - distanceMeters(right.location, targetLocation) ||
    left.id.localeCompare(right.id),
  );
  const secondaryUsed = policy.resources.secondary
    ? usedResourceIds(
        input.taskGoals,
        policy.resources.secondary.usageParamKeys,
        policy.concurrency.reusableResourceStates,
      )
    : new Set<string>();
  const secondarySelection = policy.resources.secondary
    ? resourceCandidates(world, policy.resources.secondary, input.executors, secondaryUsed)
    : undefined;
  const secondary = secondarySelection?.candidates ?? [];
  const resourceDiagnostics: AssignmentResourceDiagnostics = {
    primary: primarySelection.diagnostics,
    secondary: secondarySelection?.diagnostics,
  };
  let primarySourcePrerequisiteFound = false;
  let primarySourceEvidenceSatisfied = false;

  for (const primaryCandidate of primary) {
    let candidateObserverId = observerId;
    let candidatePrerequisite = prerequisite;
    if (policy.prerequisite && evidenceSourceBinding === "primary") {
      candidateObserverId = primaryCandidate.id;
      candidatePrerequisite = findPrerequisite(
        input.taskGoals,
        targetId,
        candidateObserverId,
        policy,
      );
      if (
        !candidatePrerequisite ||
        policy.prerequisite.invalidStates.includes(candidatePrerequisite.state)
      ) {
        continue;
      }
      primarySourcePrerequisiteFound = true;
      if (
        evidenceCount(
          events,
          targetId,
          candidateObserverId,
          candidatePrerequisite,
          policy,
        ) < policy.prerequisite.evidence.minCount
      ) {
        continue;
      }
      primarySourceEvidenceSatisfied = true;
    }
    const secondaryCandidate = policy.resources.secondary
      ? selectSecondary(primaryCandidate, secondary, policy)
      : undefined;
    if (policy.resources.secondary && !secondaryCandidate) continue;

    const selectedExecutor = policy.taskGoal.executorFrom === "secondary"
      ? secondaryCandidate?.executor
      : primaryCandidate.executor;
    if (!selectedExecutor) continue;
    const bindings: BindingContext = {
      policyId: policy.id,
      targetId,
      targetLocation,
      observerId: candidateObserverId,
      prerequisiteTaskGoalId: candidatePrerequisite?.taskGoalId,
      primary: primaryCandidate,
      secondary: secondaryCandidate,
    };
    const templateValues = {
      policyId: policy.id,
      targetId,
      primaryId: primaryCandidate.id,
      secondaryId: secondaryCandidate?.id ?? "",
      observerId: candidateObserverId ?? "",
    };
    const taskGoalPatch: TaskGoalPatch = {
      op: "create",
      taskGoalId: renderTemplate(policy.taskGoal.idTemplate, templateValues),
      parentGlobalGoalId: input.trigger.globalGoalId ?? candidatePrerequisite?.parentGlobalGoalId ?? policy.id,
      ownerAgentId: policy.taskGoal.ownerAgentId ?? input.agentId,
      group: policy.taskGoal.group,
      authorityLevel: policy.taskGoal.authorityLevel,
      objective: renderTemplate(policy.taskGoal.objectiveTemplate, templateValues),
      executorId: selectedExecutor.executorId,
      executorParams: resolveBindingRecord(policy.taskGoal.executorParams, bindings),
      preconditions: resolveBindingRecord(policy.taskGoal.preconditions, bindings),
      successCriteria: resolveBindingRecord(policy.taskGoal.successCriteria, bindings),
      dependsOn: policy.taskGoal.dependsOnPrerequisite && candidatePrerequisite
        ? [candidatePrerequisite.taskGoalId]
        : [],
      priority: policy.taskGoal.priority,
      trigger: { type: "immediate" },
      sourceAgentRunId: input.agentRunId,
      reason: renderTemplate(policy.taskGoal.reasonTemplate, templateValues),
    };
    return {
      status: "eligible",
      reason: "configured constraints produced a complete deterministic assignment",
      policyId: policy.id,
      targetId,
      resourceIds: {
        primary: primaryCandidate.id,
        secondary: secondaryCandidate?.id,
      },
      taskGoalPatch,
      acceptPatchIdPrefixes: policy.taskGoal.acceptPatchIdPrefixes,
      resourceDiagnostics,
    };
  }

  return {
    status: "unavailable",
    policyId: policy.id,
    targetId,
    resourceDiagnostics,
    reason: primary.length === 0
      ? noCandidateReason("primary", primarySelection.diagnostics)
      : evidenceSourceBinding === "primary" && !primarySourcePrerequisiteFound
        ? "configured prerequisite intent is not established for any primary resource"
        : evidenceSourceBinding === "primary" && !primarySourceEvidenceSatisfied
          ? "configured post-prerequisite evidence does not originate from an eligible primary resource"
          : secondary.length === 0 && secondarySelection
            ? noCandidateReason("secondary", secondarySelection.diagnostics)
            : "no secondary resource satisfies the configured pairing constraint",
  };
}

export function canonicalizeDeterministicAssignmentPatches(
  decision: DeterministicAssignmentDecision,
  patches: TaskGoalPatch[],
): { patches: TaskGoalPatch[]; outcome: "not_applicable" | "noop" | "canonicalized" | "rejected" } {
  if (decision.status === "not_applicable") {
    return { patches, outcome: "not_applicable" };
  }
  if (decision.status !== "eligible" || patches.length === 0) {
    return { patches: [], outcome: "noop" };
  }
  const accepted = patches.some((patch) =>
    (patch.op === "create" || patch.op === "update") &&
    decision.acceptPatchIdPrefixes.some((prefix) => patch.taskGoalId.startsWith(prefix)),
  );
  return accepted
    ? { patches: [decision.taskGoalPatch], outcome: "canonicalized" }
    : { patches: [], outcome: "rejected" };
}

function findTriggeredTarget(
  world: Record<string, unknown>,
  events: Array<Record<string, unknown>>,
  trigger: AgentRunRecord["trigger"],
  policy: DeterministicAssignmentPolicy,
): Record<string, unknown> | undefined {
  const references = new Set((trigger.entityIds ?? []).map((entry) => entry.toLowerCase()));
  for (const event of events) {
    for (const field of policy.target.referenceFields) {
      const value = pathValue(event, field);
      if (typeof value === "string" && value.length > 0) references.add(value.toLowerCase());
    }
  }
  return recordArray(world[policy.target.collection]).find((target) => {
    if (!matchesIncludes(target, policy.target.matchFields, policy.target.includesAny)) return false;
    return policy.target.referenceFields.some((field) => {
      const value = pathValue(target, field);
      return typeof value === "string" && references.has(value.toLowerCase());
    });
  });
}

function findPrerequisite(
  goals: TaskGoal[],
  targetId: string,
  observerId: string | undefined,
  policy: DeterministicAssignmentPolicy,
): TaskGoal | undefined {
  const prerequisite = policy.prerequisite;
  if (!prerequisite) return undefined;
  return goals.find((goal) => {
    const matchesGoal = prerequisite.goalIdPrefixes.some((prefix) => goal.taskGoalId.startsWith(prefix)) ||
      prerequisite.ownerAgentIds.includes(goal.ownerAgentId);
    if (!matchesGoal) return false;
    const text = JSON.stringify({
      id: goal.taskGoalId,
      objective: goal.objective,
      params: goal.executorParams,
      preconditions: goal.preconditions,
    }).toLowerCase();
    return text.includes(targetId.toLowerCase()) && (!observerId || text.includes(observerId.toLowerCase()));
  });
}

function evidenceCount(
  events: Array<Record<string, unknown>>,
  targetId: string,
  observerId: string | undefined,
  prerequisite: TaskGoal,
  policy: DeterministicAssignmentPolicy,
): number {
  const evidence = policy.prerequisite!.evidence;
  if (evidence.distinctTicks) {
    const distinctTicks = new Set<string>();
    for (const event of events) {
      const type = firstString(event.type, event.eventType)?.toLowerCase();
      if (!type || !evidence.eventTypes.some((entry) => entry.toLowerCase() === type)) continue;
      if (!fieldsMention(event, evidence.targetFields, targetId)) continue;
      if (observerId && evidence.sourceFields.length > 0 && !fieldsMention(event, evidence.sourceFields, observerId)) {
        continue;
      }
      const firstTick = finiteNumber(event.firstTickId) ?? finiteNumber(event.tickId);
      const lastTick = finiteNumber(event.lastTickId) ?? finiteNumber(event.tickId);
      if (evidence.afterGoalCreated && lastTick !== undefined && lastTick <= prerequisite.createdAtTick) continue;
      if (firstTick !== undefined && firstTick > prerequisite.createdAtTick) {
        distinctTicks.add(String(firstTick));
      }
      if (lastTick !== undefined && lastTick > prerequisite.createdAtTick) {
        distinctTicks.add(String(lastTick));
      }
      if (firstTick === undefined && lastTick === undefined) {
        distinctTicks.add(firstString(event.eventId) ?? JSON.stringify(event));
      }
    }
    return distinctTicks.size;
  }
  return events.reduce((total, event) => {
    const type = firstString(event.type, event.eventType)?.toLowerCase();
    if (!type || !evidence.eventTypes.some((entry) => entry.toLowerCase() === type)) return total;
    if (!fieldsMention(event, evidence.targetFields, targetId)) return total;
    if (observerId && evidence.sourceFields.length > 0 && !fieldsMention(event, evidence.sourceFields, observerId)) {
      return total;
    }
    const lastTick = finiteNumber(event.lastTickId) ?? finiteNumber(event.tickId);
    if (evidence.afterGoalCreated && lastTick !== undefined && lastTick <= prerequisite.createdAtTick) return total;
    return total + Math.max(1, Math.trunc(finiteNumber(event.count) ?? 1));
  }, 0);
}

function hasBlockingAssignment(
  goals: TaskGoal[],
  targetId: string,
  policy: DeterministicAssignmentPolicy,
): boolean {
  return goals.some((goal) => {
    if (!policy.concurrency.blockingStates.includes(goal.state)) return false;
    const action = firstString(goal.executorParams.action)?.toLowerCase();
    const matchesGoal = policy.concurrency.blockingGoalIdPrefixes
      .some((prefix) => goal.taskGoalId.startsWith(prefix)) ||
      (action !== undefined && policy.concurrency.blockingActions
        .some((entry) => entry.toLowerCase() === action));
    return matchesGoal && JSON.stringify({ id: goal.taskGoalId, params: goal.executorParams })
      .toLowerCase().includes(targetId.toLowerCase());
  });
}

function usedResourceIds(
  goals: TaskGoal[],
  paramKeys: string[],
  reusableStates: TaskGoal["state"][],
): Set<string> {
  const ids = new Set<string>();
  for (const goal of goals) {
    if (reusableStates.includes(goal.state)) continue;
    for (const key of paramKeys) {
      const id = firstString(pathValue(goal.executorParams, key));
      if (id) ids.add(id);
    }
  }
  return ids;
}

function resourceCandidates(
  world: Record<string, unknown>,
  selector: DeterministicAssignmentPolicy["resources"]["primary"],
  executors: ExecutorCatalogEntry[],
  usedIds: Set<string>,
): { candidates: ResourceCandidate[]; diagnostics: ResourceSelectionDiagnostics } {
  const entities = recordArray(world[selector.collection]);
  const candidates: ResourceCandidate[] = [];
  const diagnostics: ResourceSelectionDiagnostics = {
    collection: selector.collection,
    totalEntities: entities.length,
    selectorMatched: 0,
    statusRejected: 0,
    missingId: 0,
    missingLocation: 0,
    executorMissing: 0,
    alreadyUsed: 0,
    eligible: 0,
    observedStatuses: {},
    availableValues: selector.availableValues.map((value) =>
      normalizeStatus(value, selector.statusAliases)),
  };
  for (const entity of entities) {
    if (!matchesIncludes(entity, selector.matchFields, selector.includesAny)) continue;
    diagnostics.selectorMatched += 1;
    const rawStatus = firstPathString(entity, selector.statusFields);
    const normalizedStatus = rawStatus
      ? normalizeStatus(rawStatus, selector.statusAliases)
      : "<missing>";
    diagnostics.observedStatuses[normalizedStatus] =
      (diagnostics.observedStatuses[normalizedStatus] ?? 0) + 1;
    if (!isAvailable(entity, selector)) {
      diagnostics.statusRejected += 1;
      continue;
    }
    const id = firstPathString(entity, selector.idFields);
    if (!id) {
      diagnostics.missingId += 1;
      continue;
    }
    const location = firstLocation(entity, selector.locationFields);
    if (!location) {
      diagnostics.missingLocation += 1;
      continue;
    }
    const executor = executorFor(executors, id, selector);
    if (!executor) {
      diagnostics.executorMissing += 1;
      continue;
    }
    if (usedIds.has(id)) {
      diagnostics.alreadyUsed += 1;
      continue;
    }
    candidates.push({ id, location, entity, executor });
  }
  diagnostics.eligible = candidates.length;
  return { candidates, diagnostics };
}

function noCandidateReason(
  role: "primary" | "secondary",
  diagnostics: ResourceSelectionDiagnostics,
): string {
  if (diagnostics.selectorMatched === 0) {
    return `no ${role} resource matches the configured selector`;
  }
  if (diagnostics.statusRejected === diagnostics.selectorMatched) {
    return `no ${role} resource has a configured available status`;
  }
  const afterStatus = diagnostics.selectorMatched - diagnostics.statusRejected;
  if (diagnostics.missingId === afterStatus) {
    return `no ${role} resource has a configured identity`;
  }
  const afterIdentity = afterStatus - diagnostics.missingId;
  if (diagnostics.missingLocation === afterIdentity) {
    return `no ${role} resource has a valid configured location`;
  }
  const afterLocation = afterIdentity - diagnostics.missingLocation;
  if (diagnostics.executorMissing === afterLocation) {
    return `no ${role} resource exposes the configured available executor`;
  }
  const afterExecutor = afterLocation - diagnostics.executorMissing;
  if (diagnostics.alreadyUsed === afterExecutor) {
    return `all matching ${role} resources are already allocated`;
  }
  return `no ${role} resource passes all configured constraints`;
}

function selectSecondary(
  primary: ResourceCandidate,
  candidates: ResourceCandidate[],
  policy: DeterministicAssignmentPolicy,
): ResourceCandidate | undefined {
  const explicit = candidates.find((candidate) =>
    policy.resources.pairing.secondaryLinkFields
      .some((field) => firstString(pathValue(candidate.entity, field)) === primary.id),
  );
  if (explicit) return explicit;
  return candidates
    .map((candidate) => ({ candidate, distance: distanceMeters(primary.location, candidate.location) }))
    .filter((entry) => entry.distance <= policy.resources.pairing.maxDistanceMeters)
    .sort((left, right) => left.distance - right.distance || left.candidate.id.localeCompare(right.candidate.id))[0]
    ?.candidate;
}

function executorFor(
  executors: ExecutorCatalogEntry[],
  instanceId: string,
  selector: DeterministicAssignmentPolicy["resources"]["primary"],
): ExecutorCatalogEntry | undefined {
  return executors.find((executor) =>
    executor.availability === "available" &&
    executor.engineAction.toLowerCase() === selector.executorAction.toLowerCase() &&
    selector.executorInstanceFields.some((field) => firstString(pathValue(executor, field)) === instanceId),
  );
}

type BindingContext = {
  policyId: string;
  targetId: string;
  targetLocation: Location;
  observerId?: string;
  prerequisiteTaskGoalId?: string;
  primary: ResourceCandidate;
  secondary?: ResourceCandidate;
};

function resolveBindingRecord(
  value: Record<string, unknown>,
  context: BindingContext,
): Record<string, unknown> {
  return Object.fromEntries(Object.entries(value).map(([key, entry]) => [key, resolveBindingValue(entry, context)]));
}

function resolveBindingValue(value: unknown, context: BindingContext): unknown {
  if (Array.isArray(value)) return value.map((entry) => resolveBindingValue(entry, context));
  if (value && typeof value === "object") {
    return resolveBindingRecord(value as Record<string, unknown>, context);
  }
  if (typeof value !== "string" || !value.startsWith("$")) return value;
  const bindings: Record<string, unknown> = {
    "$policy.id": context.policyId,
    "$target.id": context.targetId,
    "$target.location": context.targetLocation,
    "$observer.id": context.observerId,
    "$prerequisite.taskGoalId": context.prerequisiteTaskGoalId,
    "$primary.id": context.primary.id,
    "$primary.location": context.primary.location,
    "$primary.action": context.primary.executor.engineAction,
    "$secondary.id": context.secondary?.id,
    "$secondary.location": context.secondary?.location,
    "$secondary.action": context.secondary?.executor.engineAction,
    "$compute.bearingPrimaryToTarget": bearingDegrees(context.primary.location, context.targetLocation),
    "$compute.distancePrimaryToTargetMeters": distanceMeters(context.primary.location, context.targetLocation),
  };
  return bindings[value];
}

function latestRemovalIsNewer(
  events: Array<Record<string, unknown>>,
  targetId: string,
  policy: DeterministicAssignmentPolicy,
): boolean {
  let latestRemoval = -1;
  let latestEvidence = -1;
  const removalTypes = new Set(policy.target.removalEventTypes.map((entry) => entry.toLowerCase()));
  const evidenceTypes = new Set(policy.prerequisite?.evidence.eventTypes.map((entry) => entry.toLowerCase()) ?? []);
  for (const event of events) {
    if (!fieldsMention(event, policy.target.referenceFields, targetId)) continue;
    const type = firstString(event.type, event.eventType)?.toLowerCase();
    const tick = finiteNumber(event.lastTickId) ?? finiteNumber(event.tickId) ?? 0;
    if (type && removalTypes.has(type)) latestRemoval = Math.max(latestRemoval, tick);
    if (type && evidenceTypes.has(type)) latestEvidence = Math.max(latestEvidence, tick);
  }
  return latestRemoval >= 0 && latestRemoval >= latestEvidence;
}

function latestEventLocation(
  events: Array<Record<string, unknown>>,
  targetId: string | undefined,
  referenceFields: string[],
): Location | undefined {
  return [...events]
    .reverse()
    .filter((event) => !targetId || fieldsMention(event, referenceFields, targetId))
    .map((event) => firstLocation(event, ["latestLocation", "location"]))
    .find(Boolean);
}

function firstEventField(
  events: Array<Record<string, unknown>>,
  fields: string[],
  targetId?: string,
): string | undefined {
  return events
    .filter((event) => !targetId || JSON.stringify(event).toLowerCase().includes(targetId.toLowerCase()))
    .map((event) => firstPathString(event, fields))
    .find(Boolean);
}

function matchesIncludes(record: Record<string, unknown>, fields: string[], includesAny: string[]): boolean {
  const text = fields.map((field) => String(pathValue(record, field) ?? "")).join(" ").toLowerCase();
  return includesAny.some((entry) => text.includes(entry.toLowerCase()));
}

function isAvailable(
  record: Record<string, unknown>,
  selector: DeterministicAssignmentPolicy["resources"]["primary"],
): boolean {
  const status = firstPathString(record, selector.statusFields);
  if (!status) return true;
  const normalized = normalizeStatus(status, selector.statusAliases);
  return selector.availableValues.some((entry) =>
    normalizeStatus(entry, selector.statusAliases) === normalized);
}

function normalizeStatus(value: string, aliases: Record<string, string>): string {
  let normalized = value.trim().toLowerCase();
  const normalizedAliases = new Map(Object.entries(aliases).map(([from, to]) => [
    from.trim().toLowerCase(),
    to.trim().toLowerCase(),
  ]));
  const visited = new Set<string>();
  while (normalizedAliases.has(normalized) && !visited.has(normalized)) {
    visited.add(normalized);
    normalized = normalizedAliases.get(normalized)!;
  }
  return normalized;
}

function fieldsMention(record: Record<string, unknown>, fields: string[], expected: string): boolean {
  const needle = expected.toLowerCase();
  return fields.some((field) => {
    const value = pathValue(record, field);
    if (Array.isArray(value)) return value.some((entry) => String(entry).toLowerCase() === needle);
    return typeof value === "string" && value.toLowerCase() === needle;
  });
}

function firstPathString(record: Record<string, unknown>, fields: string[]): string | undefined {
  return fields.map((field) => firstString(pathValue(record, field))).find(Boolean);
}

function firstLocation(record: Record<string, unknown>, fields: string[]): Location | undefined {
  return fields.map((field) => locationFromUnknown(pathValue(record, field))).find(Boolean);
}

function pathValue(value: unknown, path: string): unknown {
  let current: unknown = value;
  for (const segment of path.split(".")) {
    if (!current || typeof current !== "object" || Array.isArray(current)) return undefined;
    current = (current as Record<string, unknown>)[segment];
  }
  return current;
}

function renderTemplate(template: string, values: Record<string, string>): string {
  return template.replace(/\{([A-Za-z][A-Za-z0-9]*)\}/g, (_match, key: string) => values[key] ?? "");
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.filter((entry): entry is Record<string, unknown> => Boolean(entry) && typeof entry === "object" && !Array.isArray(entry))
    : [];
}

function firstString(...values: unknown[]): string | undefined {
  return values.find((value): value is string => typeof value === "string" && value.length > 0);
}

function finiteNumber(value: unknown): number | undefined {
  const number = typeof value === "number" ? value : Number(value);
  return Number.isFinite(number) ? number : undefined;
}

function locationFromUnknown(value: unknown): Location | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) return undefined;
  const record = value as Record<string, unknown>;
  const lon = finiteNumber(record.lon ?? record.longitude);
  const lat = finiteNumber(record.lat ?? record.latitude);
  const hgt = finiteNumber(record.hgt ?? record.height ?? record.altitude);
  return lon !== undefined && lat !== undefined && isUsableGeographicCoordinate(lon, lat)
    ? { lon, lat, hgt }
    : undefined;
}

function bearingDegrees(from: Location, to: Location): number {
  return geographicBearingDegrees(from, to);
}

function distanceMeters(left: Location, right: Location): number {
  return geographicDistanceMeters(left, right);
}
