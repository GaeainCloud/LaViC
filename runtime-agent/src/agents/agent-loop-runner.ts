import type { ModelRequestRecord } from "../llm/request-telemetry.js";
import { createHash } from "node:crypto";
import type { MissionGoal } from "../runtime/mission-goal.js";

import type { AgentContract } from "./agent-contract.js";
import type { AgentRunRecord } from "./agent-run-record.js";
import type {
  TaskGoalPatch,
  TaskGoal,
  TaskGoalTrigger,
} from "../runtime/task-goal-types.js";
import type {
  ExecutorCatalogEntry,
} from "../runtime/executor-catalog.js";
import {
  isPlannerInternalExecutor,
  normalizeTaskGoalExecutorParams,
} from "../runtime/task-goal-executor-params.js";
import { isTargetResolvedAction } from "../runtime/lavic-location-params.js";
import { selectTaskGoalsForAgentLoop } from "../runtime/task-goal-context-view.js";
import { taskGoalPatchSchema } from "../runtime/task-goal-types.js";
import {
  parseAgentGlobalGoalConclusion,
  type AgentGlobalGoalConclusion,
} from "../runtime/global-goal-report.js";
import {
  buildPlanningCandidateSet,
  compilePlanProposal,
  planProposalJsonSchema,
  planningCandidatePromptView,
  planProposalSchema,
  type PlanningCandidateSet,
} from "../runtime/planning-validity.js";

// ---------------------------------------------------------------------------
// AgentLoopRunner input
// ---------------------------------------------------------------------------

export interface AgentLoopInput {
  missionGoal?: MissionGoal;
  globalGoal?: { globalGoalId: string; objective: string; state?: string };
  abortSignal?: AbortSignal;
  agent: AgentContract;
  agentRunId: string;
  parentRunId?: string;
  trigger: AgentRunRecord["trigger"];
  worldSnapshotHash: string;
  eventCursor?: string;
  taskGoalGraphRevision: number;
  executorCatalogVersion: string;
  /** Runtime retry limit used to distinguish deterministic retries from model recovery branches. */
  sameTargetRetryLimit?: number;
  worldStateSummary?: Record<string, unknown>;
  /** Complete deterministic evidence; carried through the run but never rendered into the LLM prompt. */
  stageGateEvidenceState?: Record<string, unknown>;
  recentEvents?: Array<Record<string, unknown>>;
  /** Available executor entries (filtered by inputPolicy) */
  availableExecutors: ExecutorCatalogEntry[];
  /** Recovery leaves that are waiting for a material event and must not be selected by unrelated planning runs. */
  deferredRecoveryTaskGoalIds?: string[];
  /** Current TaskGoals visible to this agent (per inputPolicy) */
  visibleTaskGoals: TaskGoal[];
  /** Session memory (current phase, recent history etc.) */
  sessionMemory?: string;
}

export interface AgentLoopResult {
  record: AgentRunRecord;
  patches: TaskGoalPatch[];
  conclusion?: AgentGlobalGoalConclusion;
}

// ---------------------------------------------------------------------------
// AgentLoopLlmProvider interface (for testability)
// ---------------------------------------------------------------------------

export interface AgentLoopLlmProvider {
  generate(jsonSchema: Record<string, unknown>, prompt: string, context?: {
    abortSignal?: AbortSignal; agentId: string; agentRunId: string; missionGoal?: MissionGoal; onRequest?: (record: ModelRequestRecord) => void;
    requestClass?: "standard" | "recovery";
  }): Promise<{ raw: string }>;
}

// ---------------------------------------------------------------------------
// AgentLoopRunner
// ---------------------------------------------------------------------------

export class AgentLoopRunner {
  constructor(private llm: AgentLoopLlmProvider, private onRequest?: (record: ModelRequestRecord) => void) {}

  async run(input: AgentLoopInput): Promise<AgentLoopResult> {
    const startedAt = new Date().toISOString();
    const requiredRecoveryTaskGoalIds = input.trigger.type === "task_goal_failed"
      ? uniqueStrings([
          input.trigger.id,
          ...((input.recentEvents ?? []).flatMap((event) =>
            Array.isArray(event.taskGoalIds)
              ? event.taskGoalIds.filter((value): value is string => typeof value === "string")
              : []
          )),
        ])
      : [];
    const completeVisibleTaskGoals = input.visibleTaskGoals;
    const selectedVisibleTaskGoals = selectTaskGoalsForAgentLoop(
      completeVisibleTaskGoals,
      input.trigger,
      input.trigger.type === "task_goal_failed" ? 6 : 12,
    );
    const selectedTaskGoalIds = new Set(selectedVisibleTaskGoals.map((goal) => goal.taskGoalId));
    input = {
      ...input,
      visibleTaskGoals: [
        ...selectedVisibleTaskGoals,
        ...completeVisibleTaskGoals.filter((goal) =>
          requiredRecoveryTaskGoalIds.includes(goal.taskGoalId) &&
          !selectedTaskGoalIds.has(goal.taskGoalId)
        ),
      ],
    };
    const selectedExecutors = plannerAvailableExecutors(
      input.availableExecutors,
      input.visibleTaskGoals,
      input.trigger,
    );
    const candidatePlanMode = input.trigger.type !== "global_goal_closure" &&
      input.agent.authorityLevel === "frontline" &&
      input.agent.inputPolicy.executorCatalog.length > 0 &&
      Boolean(input.globalGoal);
    const planningCandidates = candidatePlanMode ? buildPlanningCandidateSet({
      // Candidate validity uses the complete faction evidence view. The
      // prompt-sized world summary may intentionally omit lower-priority
      // targets and must not become a planning blind spot.
      worldStateSummary: input.stageGateEvidenceState ?? input.worldStateSummary,
      visibleTaskGoals: input.visibleTaskGoals,
      availableExecutors: selectedExecutors,
      worldSnapshotHash: input.worldSnapshotHash,
      graphRevision: input.taskGoalGraphRevision,
      executorCatalogVersion: input.executorCatalogVersion,
      maxAttempts: input.sameTargetRetryLimit,
      requiredRecoveryTaskGoalIds,
      deferredRecoveryTaskGoalIds: input.deferredRecoveryTaskGoalIds,
    }) : undefined;
    const targetCandidateCount = planningCandidates
      ? planningCandidates.diagnostics.eligibleTargetCount + planningCandidates.diagnostics.recoveryTargetCount
      : 0;

    const record: AgentRunRecord = {
      agentRunId: input.agentRunId,
      parentRunId: input.parentRunId,
      agentId: input.agent.agentId,
      authorityLevel: input.agent.authorityLevel,
      trigger: input.trigger,
      input: {
        worldSnapshotHash: input.worldSnapshotHash,
        eventCursor: input.eventCursor,
        taskGoalGraphRevision: input.taskGoalGraphRevision,
        executorCatalogVersion: input.executorCatalogVersion,
        agentContractHash: input.agent.sourceHash,
        summary: {
          missionGoalId: input.missionGoal?.missionGoalId,
          globalGoalId: input.globalGoal?.globalGoalId,
          snapshotRef: typeof input.worldStateSummary?.snapshotRef === "string" ? input.worldStateSummary.snapshotRef : undefined,
          visiblePlatforms: input.agent.inputPolicy.worldState.length && Array.isArray(input.worldStateSummary?.platforms) ? input.worldStateSummary.platforms.length : 0,
          visibleTargets: input.agent.inputPolicy.worldState.length && Array.isArray(input.worldStateSummary?.targets) ? input.worldStateSummary.targets.length : 0,
          visibleCurrentTargets: input.agent.inputPolicy.worldState.length && Array.isArray(input.worldStateSummary?.currentTargets) ? input.worldStateSummary.currentTargets.length : 0,
          visibleTerminalTargets: input.agent.inputPolicy.worldState.length && Array.isArray(input.worldStateSummary?.terminalTargets) ? input.worldStateSummary.terminalTargets.length : 0,
          visibleTracks: input.agent.inputPolicy.worldState.length && Array.isArray(input.worldStateSummary?.tracks) ? input.worldStateSummary.tracks.length : 0,
          visibleEvents: input.agent.inputPolicy.events.length ? input.recentEvents?.length ?? 0 : 0,
          visibleTaskGoals: input.visibleTaskGoals.length,
          availableExecutors: selectedExecutors.length,
          worldStatePolicy: [...input.agent.inputPolicy.worldState],
          eventPolicy: [...input.agent.inputPolicy.events],
        },
      },
      output: { patches: [], notes: [] },
      status: "running",
      startedAt,
    };

    try {
      // Assemble input view per inputPolicy
      const prompt = this.#assemblePrompt(
        input,
        selectedExecutors,
        planningCandidates,
      );
      const jsonSchema = {
        type: "object",
        properties: {
          patches: { type: "array", items: { type: "object" } },
          plan: planProposalJsonSchema(),
          notes: {
            type: "array",
            maxItems: 2,
            items: { type: "string", maxLength: 160 },
          },
          conclusion: {
            anyOf: [
              { type: "null" },
              {
                type: "object",
                properties: {
                  outcome: { type: "string", enum: ["succeeded", "partial", "failed"] },
                  reason: { type: "string", maxLength: 2000 },
                  summary: { type: "string", maxLength: 8000 },
                  assessment: { type: "array", maxItems: 16, items: { type: "string", maxLength: 1000 } },
                  remainingWork: { type: "array", maxItems: 32, items: { type: "string", maxLength: 1000 } },
                  evidenceRefs: { type: "array", maxItems: 64, items: { type: "string", maxLength: 1000 } },
                },
                required: ["outcome", "reason", "summary", "assessment", "remainingWork", "evidenceRefs"],
              },
            ],
          },
        },
        required: ["patches", "notes"],
      };

      const llmResponse = await this.llm.generate(jsonSchema, prompt, {
        abortSignal: input.abortSignal, agentId: input.agent.agentId, agentRunId: input.agentRunId, missionGoal: input.missionGoal, onRequest: this.onRequest,
        requestClass: input.trigger.type === "task_goal_failed" ? "recovery" : "standard",
      });

      // Parse structured output
      let parsed: { patches: unknown[]; plan?: unknown; notes?: string[]; conclusion?: unknown };
      try {
        parsed = JSON.parse(llmResponse.raw);
      } catch {
        record.status = "failed";
        record.error = "LLM output is not valid JSON";
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }

      if (!Array.isArray(parsed.patches)) {
        record.status = "failed";
        record.error = "LLM output missing patches array";
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }

      let compiledPlan: ReturnType<typeof compilePlanProposal> | undefined;
      if (planningCandidates) {
        let repairAttempts = 0;
        let proposal: ReturnType<typeof planProposalSchema.parse> | undefined;
        const compileCandidateResponse = () => {
          if (parsed.plan === undefined || parsed.plan === null) {
            throw new Error("candidate planning response is missing plan");
          }
          if (parsed.patches.length > 0 || parsed.conclusion != null) {
            throw new Error("PlanProposal cannot be combined with raw TaskGoal patches or a final conclusion");
          }
          proposal = planProposalSchema.parse(parsed.plan);
          return compilePlanProposal({
            proposal,
            candidates: planningCandidates,
            agent: input.agent,
            agentRunId: input.agentRunId,
            globalGoalId: parentGlobalGoalId(input),
          });
        };
        try {
          compiledPlan = compileCandidateResponse();
        } catch (firstError) {
          repairAttempts = 1;
          try {
            const repairPrompt = [
              input.agent.promptBody,
              "# Planning Repair",
              `The previous PlanProposal was rejected: ${(firstError as Error).message}`,
              "Return one corrected constrained PlanProposal. Use only candidate IDs below. Do not return raw patches or a conclusion.",
              compactJson(planningCandidatePromptView(planningCandidates)),
              "# Output",
              "Return JSON with patches=[], plan={decision,objective,executionMode,maxConcurrency,completionPolicy,assignments,deferredTargets,waitFor,reason}, and at most one short note.",
            ].join("\n\n");
            const repaired = await this.llm.generate(jsonSchema, repairPrompt, {
              abortSignal: input.abortSignal,
              agentId: input.agent.agentId,
              agentRunId: input.agentRunId,
              missionGoal: input.missionGoal,
              onRequest: this.onRequest,
              requestClass: input.trigger.type === "task_goal_failed" ? "recovery" : "standard",
            });
            parsed = JSON.parse(repaired.raw);
            if (!Array.isArray(parsed.patches)) throw new Error("repair output missing patches array");
            compiledPlan = compileCandidateResponse();
          } catch (repairError) {
            record.status = "failed";
            record.error = `Invalid PlanProposal after one repair: ${(repairError as Error).message}`;
            record.output.planning = {
              mode: "candidate_plan",
              status: "rejected",
              planningSnapshotId: planningCandidates.planningSnapshotId,
              targetCandidateCount,
              executorCandidateCount: planningCandidates.executors.length,
              uniqueExecutorResourceCount: planningCandidates.diagnostics.uniqueExecutorResourceCount,
              assignmentCount: 0,
              compiledPatchCount: 0,
              repairAttempts,
              reason: (repairError as Error).message,
            };
            record.completedAt = new Date().toISOString();
            return { record, patches: [] };
          }
        }
        if (compiledPlan && proposal) {
          record.output.planning = {
            mode: "candidate_plan",
            status: compiledPlan.patches.length > 0 ? "compiled" : "no_batch",
            planningSnapshotId: planningCandidates.planningSnapshotId,
            planId: compiledPlan.planId,
            decision: proposal.decision,
            targetCandidateCount,
            executorCandidateCount: planningCandidates.executors.length,
            uniqueExecutorResourceCount: planningCandidates.diagnostics.uniqueExecutorResourceCount,
            assignmentCount: compiledPlan.assignmentCount,
            compiledPatchCount: compiledPlan.patches.length,
            repairAttempts,
            reason: proposal.reason,
            recoveryDisposition: compiledPlan.recoveryDisposition,
          };
        }
      } else if (parsed.plan !== undefined && parsed.plan !== null) {
        record.status = "failed";
        record.error = "PlanProposal is unavailable without a constrained planning candidate set";
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }

      const parsedConclusion = parseAgentGlobalGoalConclusion(parsed.conclusion);
      if (!parsedConclusion.ok) {
        record.status = "failed";
        record.error = `Invalid final goal conclusion: ${parsedConclusion.error}`;
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }
      if (parsedConclusion.conclusion && input.agent.authorityLevel !== "supervisor") {
        record.status = "failed";
        record.error = "Only a supervisor agent may conclude the final goal";
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }
      if (parsedConclusion.conclusion && parsed.patches.length > 0) {
        record.status = "failed";
        record.error = "A final goal conclusion cannot be combined with TaskGoal patches";
        record.completedAt = new Date().toISOString();
        return { record, patches: [] };
      }

      // Validate each patch
      const patches: TaskGoalPatch[] = compiledPlan ? [...compiledPlan.patches] : [];
      const notes = parsed.notes ?? [];
      for (const rawPatch of compiledPlan ? [] : parsed.patches) {
        try {
          if (input.missionGoal && rawPatch && typeof rawPatch === "object") {
            const fields = rawPatch as Record<string, unknown>;
            if (["scope", "factionId", "recordSig", "battleRunId", "controllerEpoch", "runtimeSessionId"].some((key) => key in fields)) {
              throw new Error("planner cannot supply scope");
            }
          }
          const validated = taskGoalPatchSchema.parse(normalizePlannerPatchEnvelope(rawPatch, input));
          const patch = input.missionGoal ? validated : normalizeCatalogExecutorIds(validated, input.availableExecutors);
          patches.push(patch);
        } catch (error) {
          const coerced = input.missionGoal ? undefined : coerceLegacyTaskGoalPatch(rawPatch, input);
          if (!coerced) {
            record.status = "failed";
            record.error = `Invalid TaskGoalPatch schema in LLM output: ${formatPatchSchemaError(error)}`;
            record.completedAt = new Date().toISOString();
            return { record, patches: [] };
          }
          patches.push(normalizeCatalogExecutorIds(coerced, input.availableExecutors));
          notes.push("coerced legacy artifact-style output into TaskGoalPatch");
        }
      }

      record.output.patches = patches;
      record.output.notes = notes;
      record.output.conclusion = parsedConclusion.conclusion;
      record.status = "completed";
      record.completedAt = new Date().toISOString();

      return { record, patches, conclusion: parsedConclusion.conclusion };
    } catch (err) {
      record.status = "failed";
      record.error = (err as Error).message;
      record.completedAt = new Date().toISOString();
      return { record, patches: [] };
    }
  }

  // ---------------------------------------------------------------------------
  // Private
  // ---------------------------------------------------------------------------

  #assemblePrompt(
    input: AgentLoopInput,
    availableExecutors: ExecutorCatalogEntry[],
    planningCandidates?: PlanningCandidateSet,
  ): string {
    const { agent } = input;
    const policy = agent.inputPolicy;
    const sections: string[] = [];

    // Keep role/workspace rules ahead of run-specific mission data for prompt-cache reuse.
    sections.push(agent.promptBody);

    if (input.globalGoal && !input.missionGoal) {
      sections.push("# Final Global Goal (operator objective; preserve its intent)");
      sections.push(JSON.stringify(input.globalGoal));
      sections.push(input.trigger.type === "global_goal_closure"
        ? "Runtime evidence indicates that the canonical current-target projection is empty and no unresolved physical attempt remains. Return patches=[] and a structured conclusion for the final execution report. Do not create replacement TaskGoals during this closure assessment. The executor list visible to this supervisor is policy-filtered; availableExecutors=0 does not prove that operational resources were exhausted and must not be used as that conclusion."
        : planningCandidates
          ? "Choose the next semantic planning decision from the runtime-validated Planning Candidates below. Return a PlanProposal; the runtime will compile and validate TaskGoals."
          : "Create or revise TaskGoals that advance this objective using only the visible world state and events. Every create must use parentGlobalGoalId=" + input.globalGoal.globalGoalId + ". A supervisor may submit the structured conclusion described below only after all physical attempts are terminal and the visible evidence supports ending the decision process.");
      if (input.trigger.type === "global_goal_closure" && input.worldStateSummary?.closureEvidence) {
        sections.push("# Closure Runtime Evidence");
        sections.push(compactJson(input.worldStateSummary.closureEvidence));
      }
    }
    if (input.missionGoal) {
      sections.push("# Final Mission Goal (authoritative; do not change its criteria or scope)");
      sections.push(JSON.stringify(input.missionGoal));
      sections.push("Reassess the final goal against the current faction world state, existing TaskGoals and execution feedback. Create only missing milestones or feasible actions, update or cancel obsolete goals when authorized, and return patches: [] when the current goals remain useful. Every create must use parentGlobalGoalId=" + input.missionGoal.missionGoalId + ".");
      sections.push("Milestones use kind=milestone and executorId=\"\"; actions use kind=action and a listed executor with evidenced parameters. Set parentTaskGoalId for nested goals and use dependsOn to enforce prerequisite order. When the final goal explicitly authorizes parallel work, create one sealed parallel milestone with completionPolicy=all, a bounded maxConcurrency, then create independent child actions with the same coordinationGroupId, distinct targets and distinct executors. A retry is a new action under the same parent with supersedesTaskGoalId and an incremented attemptNo; never overwrite an already dispatched action to represent another physical attempt. Use a registered machine criterion when evidence supports it; aggregate milestones use their child completion policy. Never invent scope or factionId.");
    }

    if (input.trigger.type !== "global_goal") {
      sections.push("# TaskGoal Trigger");
      sections.push(compactJson({
        type: input.trigger.type,
        id: input.trigger.id,
        globalGoalId: input.trigger.globalGoalId,
        subscriptionId: input.trigger.subscriptionId,
        eventIds: input.trigger.eventIds,
        eventTypes: input.trigger.eventTypes,
        entityIds: input.trigger.entityIds,
        semanticKeys: input.trigger.semanticKeys,
        dedupeKey: input.trigger.dedupeKey,
      }));
    }
    if (input.trigger.type === "task_goal_failed") {
      sections.push("# Replan Escalation Constraint");
      sections.push("The runtime has already exhausted deterministic same-target executor reassignment for this retry chain. Every TaskGoal listed in requiredRecoveryTaskGoalIds must receive an explicit disposition in this turn. If it remains actionable, include its recovery target in create_batch; selecting only unrelated targets is invalid. Use goal_satisfied only with authoritative terminal evidence, goal_unachievable when the branch must be abandoned, or wait_for_event only when no compatible executor is currently available. The runtime owns supersedes lineage and verifies graph commit before acknowledging recovery.");
      const escalation = input.recentEvents?.find((event) =>
        event.type === "deterministic_replan_exhausted" ||
        event.type === "task_goal_replan_model_retry"
      );
      if (escalation) {
        sections.push("# Replan Runtime Evidence");
        sections.push(compactJson(escalation));
      }
    }

    // TaskGoals (filtered per inputPolicy)
    if (input.visibleTaskGoals.length > 0) {
      sections.push("# Current TaskGoals");
      sections.push(compactJson(input.visibleTaskGoals.map((goal) =>
        compactTaskGoalForPrompt(goal, goal.taskGoalId === input.trigger.id),
      )));
    }

    if (policy.worldState.length > 0 && input.worldStateSummary) {
      sections.push("# Current World State");
      const worldView = compactWorldStateSummaryForPrompt(input.worldStateSummary);
      if (planningCandidates) {
        delete worldView.targets;
        delete worldView.currentTargets;
        delete worldView.tracks;
        delete worldView.terminalTargets;
      }
      sections.push(compactJson(worldView));
    }

    if (policy.events.length > 0 && input.recentEvents && input.recentEvents.length > 0) {
      sections.push("# Recent Events");
      sections.push(compactJson(input.recentEvents.slice(0, 6).map(compactRecentEventForPrompt)));
    }

    if (planningCandidates) {
      sections.push("# Planning Candidates (runtime-validated; choose only these opaque candidate IDs)");
      sections.push(compactJson(planningCandidatePromptView(planningCandidates)));
      sections.push("Use `plan` for this planning turn. For create_batch, assign each target at most once and each executor resource at most once. Copy only targetCandidateId and executorCandidateId from this section. The runtime owns TaskGoal IDs, hierarchy, retries, dependencies, executorId, executorParams and success criteria.");
      if (planningCandidates.requiredRecoveryTaskGoalIds.length > 0) {
        sections.push("This is a recovery turn. A create_batch plan must assign every actionable target associated with requiredRecoveryTaskGoalIds. A plan that creates work for other targets while omitting a required recovery target will be rejected.");
      }
      sections.push("If an active action must finish first, return decision=wait_for_event. If all required visible targets are already satisfied, return goal_satisfied. Do not recreate terminal or in-flight targets.");
    }

    // Executor catalog (candidate planning uses the compact validated option set above)
    if (!planningCandidates && policy.executorCatalog.length > 0 && availableExecutors.length > 0) {
      sections.push("# Available Executors");
      for (const ex of sortedAvailableExecutors(availableExecutors)) {
        const instanceId = stringValue(ex.instanceSelector.instanceId);
        const binding =
          ex.resourceBindingPolicy === "executor_instance" && instanceId
            ? `instance=${instanceId}`
            : `binding=${ex.resourceBindingPolicy}`;
        const actorName = ex.agentNameI18n ?? ex.agentName ?? "unknown";
        const actorType = ex.agentType ?? "unknown";
        const actorInstance = ex.agentInstanceId ?? instanceId ?? "unknown";
        const contract = ex.contract;
        const { properties, required } = plannerExecutorParams(ex);
        const commandExecutor = ex.commandExecutorId && ex.commandExecutorId !== ex.executorId
          ? `; commandExecutor=${ex.commandExecutorId}`
          : "";
        sections.push(
          `- ${ex.executorId}: action=${ex.engineAction}${commandExecutor}; ${binding}; ` +
          `actorName=${actorName}; actorType=${actorType}; actorInstance=${actorInstance}; ` +
          `availability=${ex.availability}; invocation=${ex.invocationKind ?? "unknown"}; ` +
          `risk=${ex.riskLevel}; requiresApproval=${contract?.requiresApproval ?? false}; ` +
          `params=${compactJson({ required, properties })}; ` +
          `successCriteria=${compactJson(contract?.successCriteria ?? {})}`,
        );
      }
    } else if (!planningCandidates && policy.executorCatalog.length > 0) {
      sections.push("# Available Executors");
      sections.push(
        "None are currently available. Do not invent an executorId or create/update an executable TaskGoal; only milestones with an empty executorId or cancellation may be proposed when a final mission is provided; otherwise return patches: [].",
      );
    }

    // Session memory
    if (policy.memory === "session" && input.sessionMemory) {
      sections.push("# Session Memory");
      sections.push(compactSessionMemoryText(input.sessionMemory));
    }

    // Output schema instruction
    sections.push("# Output");
    sections.push("Respond with a JSON object containing:");
    sections.push("- `patches`: array of TaskGoalPatch operations (create/update/cancel)");
    sections.push("- `plan`: constrained PlanProposal when Planning Candidates are present; otherwise null/omitted");
    sections.push("- `notes`: array of at most 2 concise operational notes; each note must be <= 160 characters");
    sections.push("- `conclusion`: supervisor-only final-goal assessment, or null/omitted while planning continues");
    if (!planningCandidates) sections.push("Each `patches[]` entry must be a valid TaskGoalPatch object.");
    sections.push("Do not include chain-of-thought, hidden reasoning, step-by-step analysis, or prompt restatement in `notes`.");
    if (!planningCandidates) sections.push("When no patch is needed, return `patches: []` with at most one short note.");
    if (planningCandidates) {
      sections.push("Planning Candidates are present: return `patches: []` and put the semantic decision in `plan`. Never generate TaskGoal IDs or execution parameters in this mode.");
    }
    if (agent.authorityLevel === "supervisor" && (input.globalGoal || input.missionGoal)) {
      sections.push("To end the full decision process, return patches=[] and conclusion={outcome,reason,summary,assessment,remainingWork,evidenceRefs}. Use outcome=succeeded only when visible evidence satisfies the operator objective; use partial or failed when no further useful TaskGoal can be generated. Do not conclude while an action is queued, executing, waiting for feedback, blocked, failed, or requires replanning. A conclusion is a compact assessment, not hidden reasoning.");
    } else {
      sections.push("This role cannot conclude the final goal; omit conclusion or set it to null.");
    }
    if (!planningCandidates && (input.missionGoal?.planningMode !== "decompose" || (policy.executorCatalog.length > 0 && availableExecutors.length > 0))) {
      sections.push("Copy `executorId` exactly from the Available Executors line. The usable executorId is the text between `- ` and `: action=`; never include `: action=...` or any following metadata in `executorId`.");
      sections.push("For executable runtime actions, choose the concrete Available Executor whose action and bound instance match the intended actor. Build `executorParams` only from the contract `params.properties`; do not emit `/PoiCmd`, `axnVars`, adapter fields, or undeclared action metadata.");
      sections.push("Treat contract `const` and single-value `enum` fields as fixed values. Copy contract `default` values exactly for entity-local references; never invent route, waypoint-pack, weapon, or resource identifiers.");
      sections.push("Do not use a generic executor with `action=unknown` when `executorParams` identifies a concrete actor such as `agentId`, `observedBy`, `aircraftId`, or `payloadId`.");
    }
    if (!planningCandidates) {
      sections.push("For create, use exactly this shape:");
      sections.push(JSON.stringify({
      op: "create",
      taskGoalId: "<stable-goal-id>",
      parentGlobalGoalId: parentGlobalGoalId(input),
      ownerAgentId: agent.agentId,
      group: agent.group ?? "<optional-group>",
      authorityLevel: agent.authorityLevel,
      objective: "<operator-readable objective>",
      kind: availableExecutors.length ? "action" : "milestone",
      executorId: availableExecutors.length ? "<one of Available Executors>" : "",
      executorParams: availableExecutors.length ? { "<required-contract-param>": "<value>" } : {},
      preconditions: {},
      successCriteria: {},
      dependsOn: [],
      priority: 50,
      trigger: { type: "immediate" },
      sourceAgentRunId: input.agentRunId,
      reason: "<why this goal is needed now>",
      }, null, 2));
    }
    if (input.missionGoal && !planningCandidates) {
      sections.push("For an explicitly authorized parallel group, add executionMode=\"parallel\", maxConcurrency=<positive bound>, completionPolicy=\"all\", decompositionStatus=\"sealed\" and coordinationGroupId=<stable-group-id> to its milestone. Add parentTaskGoalId and the same coordinationGroupId to each initial child action. For an ordinary replacement attempt in the same batch, add supersedesTaskGoalId=<prior-action-id> and attemptNo=<prior-attempt+1>. If the visible prior attempt has exhausted the retry limit, create a new sealed recovery-batch milestone and a materially revised action using a different available executor or method; keep supersedesTaskGoalId=<exhausted-action-id>, set attemptNo=1, and bind the action to the new milestone and coordinationGroupId. Never retry a succeeded or already evidence-satisfied target. Never add an unrelated target branch to a sealed milestone: create a new parallel batch milestone with its complete initial child set instead.");
      sections.push("Only create an action when the required executor and evidence are available; otherwise keep the milestone open and report the blocker.");
      sections.push("For an authorized update to an existing milestone, use:");
      sections.push(JSON.stringify({ op: "update", taskGoalId: "<existing-milestone-id>", expectedRevision: 1,
        changes: { objective: "<revised objective>" }, sourceAgentRunId: input.agentRunId, reason: "<why the current world state requires revision>" }));
      sections.push("For an authorized cancellation, use:");
      sections.push(JSON.stringify({ op: "cancel", taskGoalId: "<existing-milestone-id>", expectedRevision: 1,
        sourceAgentRunId: input.agentRunId, reason: "<why this milestone is obsolete>" }));
      sections.push("Copy expectedRevision from Current TaskGoals; do not use the example revision literally.");
    }
    else sections.push("Do not put `dispatch_order`, `resource_assignment`, JSON Patch (`path`/`value`), or `upsert` objects directly in `patches`; convert them into the TaskGoalPatch shape above only when a concrete runtime action executor can be selected.");
    sections.push(`You are authorized to: ${agent.outputPolicy.join(", ")}`);
    sections.push(`Authority: ${agent.authorityLevel}, Group: ${agent.group ?? "none"}`);

    return sections.join("\n\n");
  }
}

const GENERIC_EXECUTOR_ORDER = new Map<string, number>([
  ["flight-profile-executor", 0],
  ["target-binding-executor", 1],
  ["action-dispatcher", 2],
  ["todo-executor", 3],
]);

interface ExecutorSortKey {
  category: number;
  genericRank: number;
  instanceId: string;
  engineAction: string;
  executorId: string;
}

function plannerAvailableExecutors(
  entries: ExecutorCatalogEntry[],
  taskGoals: TaskGoal[] = [],
  trigger?: AgentRunRecord["trigger"],
): ExecutorCatalogEntry[] {
  if (trigger?.type === "global_goal_closure") return [];
  const candidates = entries.filter((entry) => !isPlannerInternalExecutor(entry));
  if (candidates.length <= 12) return sortedAvailableExecutors(candidates);

  const referencedExecutorIds = new Set(taskGoals
    .filter((goal) => !TERMINAL_TASK_GOAL_STATES.has(goal.state))
    .map((goal) => goal.executorId)
    .filter(Boolean));
  const triggeredGoal = trigger && ["task_goal_failed", "task_goal_blocked", "approval_returned"].includes(trigger.type)
    ? taskGoals.find((goal) => goal.taskGoalId === trigger.id)
    : undefined;
  const triggeredEntry = triggeredGoal
    ? entries.find((entry) => entry.executorId === triggeredGoal.executorId)
    : undefined;
  const triggeredAction = triggeredEntry?.engineAction;

  return candidates
    .map((entry) => ({ entry, score: plannerExecutorRelevance(
      entry,
      referencedExecutorIds,
      triggeredGoal?.executorId,
      triggeredAction,
    ) }))
    .sort((left, right) => right.score - left.score || compareAvailableExecutors(left.entry, right.entry))
    .slice(0, 12)
    .map(({ entry }) => entry)
    .sort(compareAvailableExecutors);
}

const TERMINAL_TASK_GOAL_STATES = new Set(["succeeded", "cancelled"]);

function plannerExecutorRelevance(
  entry: ExecutorCatalogEntry,
  referencedExecutorIds: Set<string>,
  triggeredExecutorId?: string,
  triggeredAction?: string,
): number {
  let score = 0;
  if (entry.executorId === triggeredExecutorId) score += 100_000;
  if (triggeredAction && entry.engineAction === triggeredAction) score += 50_000;
  if (referencedExecutorIds.has(entry.executorId)) score += 20_000;
  if (isTargetResolvedAction(entry.engineAction)) score += 10_000;
  const properties = objectRecord(entry.paramSchema.properties) ?? {};
  if (Object.keys(properties).some((key) => key.toLowerCase() === "targetid")) score += 8_000;
  if (entry.resourceBindingPolicy === "executor_instance") score += 1_000;
  if (entry.engineAction.toLowerCase() === "unknown") score -= 10_000;
  return score;
}

function plannerExecutorParams(
  entry: ExecutorCatalogEntry,
): { required: string[]; properties: Record<string, unknown> } {
  const rawProperties = objectRecord(entry.paramSchema.properties) ?? {};
  const compactProperties = Object.fromEntries(Object.entries(rawProperties)
    .map(([key, value]) => [key, compactPlannerSchema(value)]));
  const rawRequired = Array.isArray(entry.paramSchema.required)
    ? entry.paramSchema.required.filter((field): field is string => typeof field === "string")
    : [];
  if (!isTargetResolvedAction(entry.engineAction)) {
    return { required: rawRequired, properties: compactProperties };
  }
  const properties = Object.fromEntries(Object.entries(compactProperties)
    .filter(([key]) => key.toLowerCase() !== "location"));
  properties.targetId = {
    type: "string",
    description: "exact targetId from a confirmed faction-visible track; runtime resolves Location",
  };
  return {
    required: [...rawRequired.filter((field) => field.toLowerCase() !== "location"), "targetId"]
      .filter((field, index, fields) => fields.indexOf(field) === index),
    properties,
  };
}

function compactPlannerSchema(value: unknown, depth = 0): unknown {
  const record = objectRecord(value);
  if (!record || depth >= 3) return value;
  const description = stringValue(record.description);
  const properties = objectRecord(record.properties);
  return removeUndefined({
    type: record.type,
    const: record.const,
    enum: Array.isArray(record.enum) ? record.enum.slice(0, 12) : undefined,
    default: record.default,
    description: description && description.length > 160
      ? `${description.slice(0, 157)}...`
      : description,
    minimum: record.minimum,
    maximum: record.maximum,
    minItems: record.minItems,
    maxItems: record.maxItems,
    items: record.items === undefined ? undefined : compactPlannerSchema(record.items, depth + 1),
    required: Array.isArray(record.required) ? record.required.slice(0, 16) : undefined,
    properties: properties
      ? Object.fromEntries(Object.entries(properties).slice(0, 16)
        .map(([key, child]) => [key, compactPlannerSchema(child, depth + 1)]))
      : undefined,
  });
}

function sortedAvailableExecutors(
  entries: ExecutorCatalogEntry[],
): ExecutorCatalogEntry[] {
  return [...entries].sort(compareAvailableExecutors);
}

function compareAvailableExecutors(
  left: ExecutorCatalogEntry,
  right: ExecutorCatalogEntry,
): number {
  const leftKey = executorSortKey(left);
  const rightKey = executorSortKey(right);
  return compareNumber(leftKey.category, rightKey.category) ||
    compareNumber(leftKey.genericRank, rightKey.genericRank) ||
    compareText(leftKey.instanceId, rightKey.instanceId) ||
    compareText(leftKey.engineAction, rightKey.engineAction) ||
    compareText(leftKey.executorId, rightKey.executorId);
}

function executorSortKey(entry: ExecutorCatalogEntry): ExecutorSortKey {
  const genericRank = GENERIC_EXECUTOR_ORDER.get(entry.executorId);
  if (genericRank !== undefined) {
    return {
      category: 0,
      genericRank,
      instanceId: "",
      engineAction: "",
      executorId: entry.executorId,
    };
  }

  if (entry.executorId.startsWith("runtime-action:")) {
    return {
      category: 2,
      genericRank: 0,
      instanceId: stringValue(entry.instanceSelector.instanceId) ??
        runtimeActionInstanceId(entry.executorId) ??
        "",
      engineAction: entry.engineAction,
      executorId: entry.executorId,
    };
  }

  return {
    category: 1,
    genericRank: 0,
    instanceId: "",
    engineAction: "",
    executorId: entry.executorId,
  };
}

function runtimeActionInstanceId(executorId: string): string | undefined {
  return /^runtime-action:([^:]+):/.exec(executorId)?.[1];
}

function compareNumber(left: number, right: number): number {
  return left === right ? 0 : left < right ? -1 : 1;
}

/**
 * The model selects the operation, while the runtime owns run provenance. A
 * small revision alias is accepted because older workspace prose referred to
 * the current goal "revision" before the wire field was named
 * `expectedRevision`. This does not repair semantic fields or broaden the
 * model's authority.
 */
function normalizePlannerPatchEnvelope(value: unknown, input: AgentLoopInput): unknown {
  const raw = objectRecord(value);
  if (!raw) return value;
  const op = stringValue(raw.op);
  if (!op || !["create", "update", "cancel"].includes(op)) return value;
  const normalized: Record<string, unknown> = {
    ...raw,
    sourceAgentRunId: input.agentRunId,
  };
  // JSON-producing models commonly serialize absent optional fields as null.
  // The TaskGoal wire contract represents absence by omitting those fields, so
  // normalize only schema-optional/defaulted properties before validation.
  if (op === "create") {
    for (const key of [
      "kind",
      "parentTaskGoalId",
      "coordinationGroupId",
      "executionMode",
      "maxConcurrency",
      "completionPolicy",
      "supersedesTaskGoalId",
      "attemptNo",
      "contribution",
      "decompositionStatus",
      "group",
      "executorId",
      "executorParams",
      "preconditions",
      "successCriteria",
      "dependsOn",
      "priority",
    ]) {
      if (normalized[key] === null) delete normalized[key];
    }
    const successCriteria = objectRecord(normalized.successCriteria);
    const nestedContribution = stringValue(successCriteria?.contribution);
    if (!stringValue(normalized.contribution) && nestedContribution) {
      normalized.contribution = nestedContribution;
      const { contribution: _nestedContribution, ...canonicalSuccessCriteria } = successCriteria!;
      normalized.successCriteria = canonicalSuccessCriteria;
    }
  }
  if (op === "update") {
    const changes = objectRecord(normalized.changes);
    if (changes) {
      normalized.changes = Object.fromEntries(
        Object.entries(changes).filter(([, field]) => field !== null),
      );
    }
  }
  if ((op === "update" || op === "cancel") && normalized.expectedRevision === undefined) {
    const revision = integerValue(raw.rev ?? raw.revision);
    if (revision !== undefined) normalized.expectedRevision = revision;
  }
  delete normalized.rev;
  delete normalized.revision;
  return normalized;
}

function formatPatchSchemaError(error: unknown): string {
  const issues = objectRecord(error)?.issues;
  if (Array.isArray(issues)) {
    const formatted = issues.slice(0, 4).map((issue) => {
      const record = objectRecord(issue);
      const path = Array.isArray(record?.path) ? record.path.map(String).join(".") : "patch";
      return `${path || "patch"}: ${stringValue(record?.message) ?? "invalid value"}`;
    });
    if (formatted.length > 0) return formatted.join("; ");
  }
  return error instanceof Error ? error.message : String(error);
}

function compareText(left: string, right: string): number {
  return left === right ? 0 : left < right ? -1 : 1;
}

function coerceLegacyTaskGoalPatch(
  value: unknown,
  input: AgentLoopInput,
): TaskGoalPatch | undefined {
  const raw = objectRecord(value);
  if (!raw) return undefined;
  const op = stringValue(raw.op);
  if (op === "update") {
    return coerceLegacyTaskGoalUpdatePatch(raw, input);
  }
  if (op === "cancel") {
    return undefined;
  }

  const body = firstRecord(
    raw.value,
    raw.data,
    raw.taskGoal,
    raw.goal,
    raw.fields,
    raw,
  );
  if (!body) return undefined;

  const dispatch = firstRecord(
    body.dispatch_order,
    body.dispatchOrder,
    body.command,
    body.payload,
    raw.dispatch_order,
    raw.dispatchOrder,
    raw.payload,
  );
  const source = { ...body, ...(dispatch ?? {}) };
  const action = stringValue(
    source.action ??
      source.actionKeyword ??
      source.engineAction,
  );
  const actorId = stringValue(
    source.agent_id ??
      source.agentId ??
      source.executorInstanceId ??
      source.observedBy ??
      source.payloadId ??
      source.aircraftId ??
      source.actorId ??
      body.executorId ??
      raw.executorId,
  );
  const targetId = stringValue(
    source.targetId ??
      source.target_id ??
      source.fireSourceId ??
      source.TargetFireSourceId ??
      body.fireSourceId ??
      raw.fireSourceId,
  );
  const executor = resolveExecutor({
    availableExecutors: input.availableExecutors,
    explicitExecutorId: stringValue(raw.executorId ?? body.executorId),
    actorId,
    action,
  });
  if (!executor) return undefined;

  const executorParams = normalizeTaskGoalExecutorParams(buildExecutorParams({
    source,
    targetId,
    action: action ?? executor.engineAction,
  }), {
    executorId: executor.executorId,
    catalogExecutor: executor,
  });
  const taskGoalId = stringValue(
    raw.taskGoalId ??
      raw.goalId ??
      body.taskGoalId ??
      body.goalId ??
      source.taskGoalId,
  ) ?? stableGoalId([
    "taskgoal",
    input.agent.agentId,
    executor.executorId,
    action ?? executor.engineAction,
    actorId ?? "",
    targetId ?? "",
    JSON.stringify(executorParams),
  ]);

  const patch = {
    op: "create",
    taskGoalId,
    parentGlobalGoalId: parentGlobalGoalId(input),
    kind: stringValue(body.kind ?? raw.kind) === "milestone" ? "milestone" : "action",
    parentTaskGoalId: stringValue(body.parentTaskGoalId ?? raw.parentTaskGoalId),
    coordinationGroupId: stringValue(body.coordinationGroupId ?? raw.coordinationGroupId),
    executionMode: ["sequential", "parallel"].includes(stringValue(body.executionMode ?? raw.executionMode) ?? "")
      ? stringValue(body.executionMode ?? raw.executionMode) as "sequential" | "parallel"
      : undefined,
    maxConcurrency: integerValue(body.maxConcurrency ?? raw.maxConcurrency),
    completionPolicy: ["all", "any"].includes(stringValue(body.completionPolicy ?? raw.completionPolicy) ?? "")
      ? stringValue(body.completionPolicy ?? raw.completionPolicy) as "all" | "any"
      : undefined,
    supersedesTaskGoalId: stringValue(body.supersedesTaskGoalId ?? raw.supersedesTaskGoalId),
    attemptNo: integerValue(body.attemptNo ?? raw.attemptNo),
    physicalAttemptNo: integerValue(body.physicalAttemptNo ?? raw.physicalAttemptNo),
    ownerAgentId: stringValue(body.ownerAgentId ?? raw.ownerAgentId) ?? input.agent.agentId,
    group: stringValue(body.group ?? raw.group) ?? input.agent.group,
    authorityLevel: input.agent.authorityLevel,
    objective: stringValue(body.objective ?? raw.objective ?? body.title ?? raw.title) ??
      objectiveFor(action ?? executor.engineAction, actorId, targetId),
    executorId: executor.executorId,
    executorParams,
    preconditions: objectRecord(body.preconditions ?? raw.preconditions) ?? {},
    successCriteria: objectRecord(body.successCriteria ?? raw.successCriteria) ?? {},
    dependsOn: stringArray(body.dependsOn ?? raw.dependsOn),
    priority: integerValue(body.priority ?? raw.priority) ?? 50,
    trigger: triggerRecord(body.trigger ?? raw.trigger),
    sourceAgentRunId: input.agentRunId,
    reason: stringValue(body.reason ?? raw.reason) ??
      "Legacy artifact-style agent output resolved to executable TaskGoal.",
  };

  try {
    return taskGoalPatchSchema.parse(patch);
  } catch {
    return undefined;
  }
}

function coerceLegacyTaskGoalUpdatePatch(
  raw: Record<string, unknown>,
  input: AgentLoopInput,
): TaskGoalPatch | undefined {
  const taskGoalId = stringValue(raw.taskGoalId ?? raw.goalId ?? raw.id);
  if (!taskGoalId) return undefined;
  const existing = input.visibleTaskGoals.find((goal) => goal.taskGoalId === taskGoalId);
  const expectedRevision = integerValue(
    raw.expectedRevision ??
      raw.revision ??
      raw.rev ??
      existing?.revision,
  );
  if (expectedRevision === undefined) return undefined;

  const hasDependsOn = Array.isArray(raw.dependsOn) || stringValue(raw.dependsOn);
  const hasTrigger = raw.trigger !== undefined;
  const changes = removeUndefined({
    objective: stringValue(raw.objective),
    executorId: stringValue(raw.executorId),
    executorParams: objectRecord(raw.executorParams),
    preconditions: objectRecord(raw.preconditions),
    successCriteria: objectRecord(raw.successCriteria),
    dependsOn: hasDependsOn ? stringArray(raw.dependsOn) : undefined,
    priority: integerValue(raw.priority),
    trigger: hasTrigger ? triggerRecord(raw.trigger) : undefined,
  });
  if (Object.keys(changes).length === 0) return undefined;

  const patch = {
    op: "update",
    taskGoalId,
    expectedRevision,
    changes,
    sourceAgentRunId: stringValue(raw.sourceAgentRunId) ?? input.agentRunId,
    reason: stringValue(raw.reason) ??
      "Legacy top-level update output resolved to TaskGoalPatch.",
  };

  try {
    return taskGoalPatchSchema.parse(patch);
  } catch {
    return undefined;
  }
}

function resolveExecutor(input: {
  availableExecutors: ExecutorCatalogEntry[];
  explicitExecutorId?: string;
  actorId?: string;
  action?: string;
}): ExecutorCatalogEntry | undefined {
  if (input.explicitExecutorId) {
    const exact = input.availableExecutors.find((entry) =>
      entry.executorId === input.explicitExecutorId,
    );
    if (exact && (!input.action || executorMatchesAction(exact, input.action))) {
      return exact;
    }
  }
  if (!input.actorId && !input.action) {
    return undefined;
  }
  const actorMatches = input.actorId
    ? input.availableExecutors.filter((entry) =>
        stringValue(entry.instanceSelector.instanceId) === input.actorId ||
        entry.executorId === input.actorId,
      )
    : input.availableExecutors;
  const actionMatches = input.action
    ? actorMatches.filter((entry) =>
        entry.engineAction === input.action ||
        entry.description === input.action ||
        entry.executorId.endsWith(`:${sanitizeId(input.action!)}`),
      )
    : actorMatches;
  if (actionMatches.length === 1) return actionMatches[0];
  if (actionMatches.length > 1 && input.actorId) return actionMatches[0];
  if (!input.action && actorMatches.length === 1) return actorMatches[0];
  if (input.action) {
    const globalActionMatches = input.availableExecutors.filter((entry) =>
      executorMatchesAction(entry, input.action!),
    );
    if (globalActionMatches.length === 1) return globalActionMatches[0];
  }
  return undefined;
}

function executorMatchesAction(
  entry: ExecutorCatalogEntry,
  action: string,
): boolean {
  const expected = normalizeComparable(action);
  if (!expected) return false;
  return [
    entry.engineAction,
    entry.description,
    entry.executorId,
  ].some((value) => normalizeComparable(value).includes(expected));
}

function buildExecutorParams(input: {
  source: Record<string, unknown>;
  targetId?: string;
  action: string;
}): Record<string, unknown> {
  const params = objectRecord(input.source.params ?? input.source.commandParams) ?? {};
  const waypoint = objectRecord(input.source.waypoint);
  const dropLocation = objectRecord(input.source.dropLocation);
  const targetLocation = objectRecord(input.source.targetLocation ?? input.source.location) ?? dropLocation;
  const next: Record<string, unknown> = {
    ...params,
    ...copyKnownParams(input.source),
  };
  if (input.action && next.action === undefined) {
    next.action = input.action;
  }
  if (input.targetId && next.targetId === undefined) {
    next.targetId = input.targetId;
  }
  if (input.action === "NewHeading" && waypoint && next.params === undefined) {
    next.params = compactLocation(waypoint);
  }
  if (targetLocation) {
    next.targetLocation = compactLocation(targetLocation);
  }
  if (dropLocation) {
    next.dropLocation = compactLocation(dropLocation);
  }
  return removeUndefined(next);
}

function copyKnownParams(source: Record<string, unknown>): Record<string, unknown> {
  const keys = [
    "fireSourceId",
    "TargetFireSourceId",
    "aircraftId",
    "observedBy",
    "actorId",
    "payloadId",
    "payloadType",
    "payloadCount",
    "observationRadiusMeters",
    "completionRadiusMeters",
    "dropRadiusMeters",
    "LaunchWpk",
    "CommandSpeedMps",
    "CommandHeadingDeg",
    "CommandHeightM",
    "carrierAircraftId",
    "assignmentKey",
    "assignmentId",
  ];
  return Object.fromEntries(keys
    .filter((key) => source[key] !== undefined)
    .map((key) => [key, source[key]]));
}

function compactLocation(value: Record<string, unknown>): Record<string, unknown> {
  return removeUndefined({
    lon: numberValue(value.lon ?? value.lng ?? value.longitude),
    lat: numberValue(value.lat ?? value.latitude),
    hgt: numberValue(value.hgt ?? value.alt ?? value.height),
  });
}

function triggerRecord(value: unknown): TaskGoalTrigger {
  const record = objectRecord(value);
  if (!record) return { type: "immediate" };
  const type = stringValue(record.type);
  if (type === "on_event" && Array.isArray(record.eventTypes)) {
    const eventTypes = stringArray(record.eventTypes);
    if (eventTypes.length > 0) return { type, eventTypes };
  }
  if (type === "on_tick") {
    const everyTicks = integerValue(record.everyTicks);
    if (everyTicks && everyTicks > 0) return { type, everyTicks };
  }
  if (type === "on_blackboard_change") {
    const blackboardRegion = stringValue(record.blackboardRegion);
    if (blackboardRegion) {
      const blackboardKey = stringValue(record.blackboardKey);
      const minRevision = integerValue(record.minRevision);
      return removeUndefined({
        type,
        blackboardRegion,
        blackboardKey,
        minRevision,
      }) as TaskGoalTrigger;
    }
  }
  return { type: "immediate" };
}

function parentGlobalGoalId(input: AgentLoopInput): string {
  if (input.trigger.type === "global_goal" || input.trigger.type === "global_goal_closure") return input.trigger.id;
  if (input.trigger.globalGoalId) return input.trigger.globalGoalId;
  return input.visibleTaskGoals[0]?.parentGlobalGoalId ?? "global-goal";
}

function objectiveFor(action: string, actorId?: string, targetId?: string): string {
  return [
    "Execute",
    action,
    actorId ? `with ${actorId}` : undefined,
    targetId ? `for ${targetId}` : undefined,
  ].filter((entry): entry is string => Boolean(entry)).join(" ");
}

function stableGoalId(parts: unknown[]): string {
  return `tg_${createHash("sha1").update(JSON.stringify(parts)).digest("hex").slice(0, 16)}`;
}

function firstRecord(...values: unknown[]): Record<string, unknown> | undefined {
  for (const value of values) {
    const record = objectRecord(value);
    if (record) return record;
  }
  return undefined;
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function compactTaskGoalForPrompt(
  taskGoal: TaskGoal,
  triggerFocus = false,
): Record<string, unknown> {
  return removeUndefined({
    id: taskGoal.taskGoalId,
    kind: taskGoal.kind,
    state: taskGoal.state,
    rev: taskGoal.revision,
    owner: taskGoal.ownerAgentId,
    group: taskGoal.group,
    objective: taskGoal.objective,
    contribution: taskGoal.contribution,
    parentTaskGoalId: taskGoal.parentTaskGoalId,
    coordinationGroupId: taskGoal.coordinationGroupId,
    executionMode: taskGoal.executionMode,
    maxConcurrency: taskGoal.maxConcurrency,
    completionPolicy: taskGoal.completionPolicy,
    supersedesTaskGoalId: taskGoal.supersedesTaskGoalId,
    attemptNo: taskGoal.attemptNo,
    physicalAttemptNo: taskGoal.physicalAttemptNo,
    decompositionStatus: taskGoal.decompositionStatus,
    priority: taskGoal.priority,
    updatedAtTick: taskGoal.updatedAtTick,
    executor: compactExecutorRef(taskGoal.executorId, taskGoal.executorParams),
    failureReason: triggerFocus ? taskGoal.failureReason : undefined,
    preconditions: triggerFocus ? compactGoalEvidence(taskGoal.preconditions) : undefined,
    successCriteria: triggerFocus ? compactGoalEvidence(taskGoal.successCriteria) : undefined,
    dependsOn: nonEmptyArray(taskGoal.dependsOn),
  });
}

function compactGoalEvidence(value: Record<string, unknown>): Record<string, unknown> | undefined {
  const fields = [
    "type",
    "targetId",
    "targetRole",
    "confirmedTrackId",
    "sourceAgentId",
    "effectState",
    "effectReason",
    "engineStatus",
    "acceptedTargetEffects",
    "events",
  ];
  const compact = removeUndefined(Object.fromEntries(fields.map((field) => [field, value[field]])));
  return hasEntries(compact) ? compact : undefined;
}

function compactSessionMemoryText(value: string): string {
  const parsed = jsonObject(value);
  if (!parsed) return value;
  const recentEvents = Array.isArray(parsed.recentEvents)
    ? parsed.recentEvents
    : [];
  const activeTodos = Array.isArray(parsed.activeTodos)
    ? parsed.activeTodos
    : [];
  return compactJson(removeUndefined({
    tickId: parsed.tickId,
    simTime: parsed.simTime,
    recentEventCount: recentEvents.length,
    lastEvent: compactEventRef(recentEvents.at(-1)),
    activeTodos: nonEmptyArray(activeTodos.slice(0, 8).map(compactTodoRef).filter(hasEntries)),
  }));
}

function compactTodoRef(value: unknown): Record<string, unknown> {
  const todo = objectRecord(value) ?? {};
  return removeUndefined({
    goalId: todo.goalId,
    state: todo.state,
    executor: compactExecutorRef(stringValue(todo.executorId)),
  });
}

function compactEventRef(value: unknown): Record<string, unknown> | undefined {
  const event = objectRecord(value);
  if (!event) return undefined;
  return removeUndefined({
    eventId: event.eventId ?? event.id,
    type: event.type ?? event.eventType,
  });
}

function compactWorldStateSummaryForPrompt(
  value: Record<string, unknown>,
): Record<string, unknown> {
  const viewRole = stringValue(value.viewRole);
  return removeUndefined({
    recordSig: value.recordSig,
    snapshotRef: value.snapshotRef,
    tickTime: value.tickTime,
    simTime: value.simTime,
    simulationClockAvailable: value.simulationClockAvailable,
    health: value.health,
    viewRole,
    counts: value.counts,
    closureEvidence: value.closureEvidence,
    scope: compactPromptScope(value.scope),
    platforms: nonEmptyArray(recordArray(value.platforms).slice(0, 10).map((platform) =>
      compactPromptPlatform(platform, viewRole),
    )),
    targets: nonEmptyArray(uniquePromptTargetRecords(recordArray(value.targets)).slice(0, 12).map(compactPromptTarget)),
    currentTargets: nonEmptyArray(uniquePromptTargetRecords(recordArray(value.currentTargets)).slice(0, 12).map(compactPromptTarget)),
    terminalTargets: nonEmptyArray(uniquePromptTargetRecords(recordArray(value.terminalTargets)).slice(0, 8).map(compactPromptTarget)),
    tracks: nonEmptyArray(uniquePromptTargetRecords(recordArray(value.tracks)).slice(0, 12).map(compactPromptTrack)),
    resourceState: nonEmptyArray(recordArray(value.resourceState).slice(0, 8).map(compactPromptResourceState)),
    commandAcks: nonEmptyArray(recordArray(value.commandAcks).slice(0, 6).map(compactPromptCommandAck)),
    executionFeedback: nonEmptyArray(recordArray(value.executionFeedback).slice(-12).map((feedback) => removeUndefined({
      commandId: feedback.commandId,
      taskGoalId: feedback.taskGoalId,
      state: feedback.state,
      diagnostic: feedback.diagnostic,
    }))),
    deterministicAssignmentCandidate: value.deterministicAssignmentCandidate,
  });
}

function uniquePromptTargetRecords(
  records: Array<Record<string, unknown>>,
): Array<Record<string, unknown>> {
  const seen = new Set<string>();
  return records.filter((record) => {
    const key = stringValue(
      record.targetId ?? record.canonicalTargetId ?? record.semanticId ?? record.fireSourceId,
    );
    if (!key) return true;
    const normalized = key.toLowerCase();
    if (seen.has(normalized)) return false;
    seen.add(normalized);
    return true;
  });
}

function compactPromptScope(value: unknown): Record<string, unknown> | undefined {
  const scope = objectRecord(value);
  if (!scope) return undefined;
  return removeUndefined({
    ids: nonEmptyStringArray(scope.entityIds, 20),
    triggerIds: nonEmptyStringArray(scope.triggerEntityIds, 12),
    goalIds: nonEmptyStringArray(scope.taskGoalIds, 8),
  });
}

function compactPromptPlatform(
  platform: Record<string, unknown>,
  viewRole?: string,
): Record<string, unknown> {
  const kind = promptPlatformKind(platform);
  const base = {
    id: platform.id,
    agentId: distinctStringValue(platform.agentId, platform.id),
    label: platform.label ?? platform.displayName ?? platform.agentNameI18n ?? platform.agentName,
    type: platform.type ?? platform.agentType ?? platform.agentKeyword,
    iffcode: platform.iffcode,
    kind,
    status: platform.status,
    speed: roundPromptMetric(platform.speed),
    heading: roundPromptMetric(platform.heading),
    missionPhase: platform.missionPhase,
    position: compactPromptLocation(platform.position ?? platform.location),
  };
  if (viewRole === "observe_fire" || viewRole === "plan_suppression") {
    return removeUndefined({
      ...base,
      sensing: nonEmptyArray(recordArray(platform.sensing).slice(0, 3).map(compactPromptSensing)),
    });
  }
  if (
    viewRole === "assign_resources" ||
    viewRole === "build_commands" ||
    viewRole === "review_dispatch"
  ) {
    return removeUndefined({
      ...base,
      payloadType: platform.payloadType,
      fireBombsRemaining: platform.fireBombsRemaining,
      carrierAircraftId: platform.carrierAircraftId,
    });
  }
  return removeUndefined({
    ...base,
    payloadType: platform.payloadType,
    fireBombsRemaining: platform.fireBombsRemaining,
    carrierAircraftId: platform.carrierAircraftId,
    sensing: nonEmptyArray(recordArray(platform.sensing).slice(0, 3).map(compactPromptSensing)),
  });
}

function compactPromptSensing(
  sensing: Record<string, unknown>,
): Record<string, unknown> {
  return removeUndefined({
    type: sensing.type,
    rangeMeters: roundPromptMetric(sensing.rangeMeters ?? sensing.radius),
    usage: sensing.usage,
    passive: sensing.passive,
  });
}

function compactPromptTarget(
  target: Record<string, unknown>,
): Record<string, unknown> {
  const id = target.id;
  const fireSourceId = target.fireSourceId;
  const canonicalTargetId = distinctStringValue(target.canonicalTargetId, fireSourceId);
  const semanticId = distinctStringValue(target.semanticId, fireSourceId, canonicalTargetId);
  return removeUndefined({
    id,
    targetId: distinctStringValue(target.targetId, id),
    label: target.label ?? target.targetName,
    canonicalTargetId,
    semanticId,
    fireSourceId,
    targetType: target.targetType,
    targetRole: target.targetRole,
    semanticTags: nonEmptyStringArray(target.semanticTags, 8),
    identityStatus: target.identityStatus,
    affiliation: target.affiliation,
    discoveryStatus: target.discoveryStatus,
    type: target.type,
    status: target.status,
    ewSuppressed: target.ewSuppressed,
    radarScanState: target.radarScanState,
    suppressionSourceAgentId: target.suppressionSourceAgentId,
    effectState: target.effectState,
    effectSourceAgentId: target.effectSourceAgentId,
    effect: target.effect,
    effectReason: target.effectReason,
    engineStatus: target.engineStatus,
    confidence: roundPromptConfidence(target.confidence),
    remainingBombs: target.remainingBombs,
    requiredBombs: target.requiredBombs,
    sourceAgentId: target.sourceAgentId,
    detectedBy: target.detectedBy,
    location: compactPromptLocation(target.location ?? target.position),
  });
}

function compactPromptTrack(
  track: Record<string, unknown>,
): Record<string, unknown> {
  return removeUndefined({
    id: track.id,
    trackId: track.trackId,
    targetId: track.targetId,
    sourceAgentId: track.sourceAgentId,
    targetType: track.targetType,
    targetName: track.targetName,
    targetRole: track.targetRole,
    identityStatus: track.identityStatus,
    affiliation: track.affiliation,
    discoveryStatus: track.discoveryStatus,
    status: track.status,
    confirmed: track.confirmed,
    lastSeenTick: track.lastSeenTick,
    confidence: roundPromptConfidence(track.confidence),
    location: compactPromptLocation(track.location ?? track.position),
  });
}

function compactPromptResourceState(
  resource: Record<string, unknown>,
): Record<string, unknown> {
  return removeUndefined({
    id: resource.id,
    resourceId: resource.resourceId,
    agentId: resource.agentId,
    entityId: resource.entityId,
    type: resource.type ?? resource.resourceType,
    status: resource.status ?? resource.state,
    assignedTo: resource.assignedTo,
    boundTo: resource.boundTo,
    targetId: resource.targetId,
    fireSourceId: resource.fireSourceId,
    taskGoalId: resource.taskGoalId,
  });
}

function compactPromptCommandAck(
  ack: Record<string, unknown>,
): Record<string, unknown> {
  return removeUndefined({
    commandId: ack.commandId,
    status: ack.status,
    action: ack.action,
    agentId: ack.agentId,
    targetId: ack.targetId,
    fireSourceId: ack.fireSourceId,
    taskGoalId: ack.taskGoalId,
  });
}

function compactRecentEventForPrompt(
  event: Record<string, unknown>,
): Record<string, unknown> {
  const fireSourceId = event.fireSourceId;
  const canonicalTargetId = distinctStringValue(event.canonicalTargetId, fireSourceId);
  const semanticId = distinctStringValue(event.semanticId, fireSourceId, canonicalTargetId);
  return removeUndefined({
    type: event.type ?? event.eventType,
    count: event.count,
    firstTickId: event.firstTickId ?? event.tickId,
    lastTickId: event.lastTickId ?? event.tickId,
    firstSimTime: event.firstSimTime ?? event.simTime,
    lastSimTime: event.lastSimTime ?? event.simTime,
    sourceAgentId: event.sourceAgentId,
    detectedBy: event.detectedBy,
    targetId: event.targetId,
    fireSourceId,
    canonicalTargetId,
    semanticId,
    confidence: roundPromptConfidence(event.confidence),
    status: event.status,
    commandId: event.commandId,
    latestLocation: compactPromptLocation(event.latestLocation ?? event.location),
    latestSensorLocation: compactPromptLocation(event.latestSensorLocation ?? event.sensorLocation),
    latestDistance: roundPromptMetric(event.latestDistance ?? event.distance),
  });
}

function compactPromptLocation(value: unknown): Record<string, unknown> | undefined {
  const record = objectRecord(value);
  if (!record) return undefined;
  return removeUndefined({
    lon: roundPromptCoordinate(record.lon ?? record.lng ?? record.longitude),
    lat: roundPromptCoordinate(record.lat ?? record.latitude),
    hgt: roundPromptMetric(record.hgt ?? record.alt ?? record.height),
  });
}

function roundPromptCoordinate(value: unknown): number | undefined {
  return roundPromptNumber(value, 6);
}

function roundPromptMetric(value: unknown): number | undefined {
  return roundPromptNumber(value, 1);
}

function roundPromptConfidence(value: unknown): number | undefined {
  return roundPromptNumber(value, 3);
}

function roundPromptNumber(value: unknown, digits: number): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? Number(parsed.toFixed(digits)) : undefined;
}

function distinctStringValue(
  value: unknown,
  ...duplicates: unknown[]
): string | undefined {
  const text = stringValue(value);
  if (!text) return undefined;
  return duplicates.some((entry) => sameStringValue(text, entry))
    ? undefined
    : text;
}

function sameStringValue(left: unknown, right: unknown): boolean {
  const leftText = stringValue(left);
  const rightText = stringValue(right);
  return Boolean(leftText && rightText && leftText === rightText);
}

function promptPlatformKind(platform: Record<string, unknown>): string {
  const text = [
    platform.label,
    platform.entitySignature,
    platform.agentKeyword,
    platform.payloadType,
    platform.type,
  ].filter((entry) => typeof entry === "string" && entry.length > 0)
    .join(" ")
    .toLowerCase();
  if (
    text.includes("fire-source") ||
    text.includes("fire_source") ||
    text.includes("fire source")
  ) {
    return "fire_source";
  }
  if (
    text.includes("munition") ||
    text.includes("fire-bomb") ||
    text.includes("fire_suppression_bomb")
  ) {
    return "munition";
  }
  if (
    text.includes("airtanker") ||
    text.includes("aircraft") ||
    text.includes("y5")
  ) {
    return "airtanker";
  }
  if (
    text.includes("uav") ||
    text.includes("observer") ||
    text.includes("evtol") ||
    text.includes("slmh")
  ) {
    return "uav";
  }
  if (text.includes("fire_bomb")) {
    return "munition";
  }
  return "platform";
}

function compactExecutorRef(
  executorId: string | undefined,
  executorParams?: Record<string, unknown>,
): Record<string, unknown> | undefined {
  if (!executorId) return undefined;
  const match = /^runtime-action:([^:]+):(.+)$/.exec(executorId);
  const params = compactExecutorParams(executorParams);
  if (!match) return removeUndefined({ id: executorId, params });
  return removeUndefined({
    instanceId: match[1],
    action: stringValue(executorParams?.action) ?? readableRuntimeAction(match[2]),
    params,
  });
}

function compactExecutorParams(
  value: Record<string, unknown> | undefined,
): Record<string, unknown> | undefined {
  if (!value) return undefined;
  const preferred = [
    "targetId", "LaunchWpk", "launchWpk", "action", "routeId", "weaponId",
    "payloadId", "aircraftId", "agentId", "observedBy",
  ];
  const selected = new Map<string, unknown>();
  for (const key of preferred) {
    if (value[key] !== undefined) selected.set(key, value[key]);
  }
  for (const [key, entry] of Object.entries(value)) {
    if (selected.size >= 12 || selected.has(key)) continue;
    if (["string", "number", "boolean"].includes(typeof entry)) selected.set(key, entry);
  }
  return selected.size > 0 ? Object.fromEntries(selected) : undefined;
}

function readableRuntimeAction(value: string): string {
  const parts = value.split("_").filter((part) => part.length > 0);
  return parts.at(-1) ?? value;
}

function jsonObject(value: string): Record<string, unknown> | undefined {
  try {
    return objectRecord(JSON.parse(value));
  } catch {
    return undefined;
  }
}

function recordArray(value: unknown): Array<Record<string, unknown>> {
  return Array.isArray(value)
    ? value.map(objectRecord).filter((entry): entry is Record<string, unknown> => Boolean(entry))
    : [];
}

function nonEmptyStringArray(value: unknown, limit: number): string[] | undefined {
  if (!Array.isArray(value)) return undefined;
  const items = value
    .filter((entry): entry is string => typeof entry === "string" && entry.trim().length > 0)
    .map((entry) => entry.trim())
    .slice(0, limit);
  return items.length > 0 ? items : undefined;
}

function normalizeCatalogExecutorIds(
  patch: TaskGoalPatch,
  availableExecutors: ExecutorCatalogEntry[],
): TaskGoalPatch {
  if (patch.op === "create") {
    const executorId = catalogExecutorIdFromPatchValue(
      patch.executorId,
      patch.executorParams,
      availableExecutors,
    );
    return executorId === patch.executorId
      ? patch
      : { ...patch, executorId };
  }

  if (patch.op === "update" && patch.changes.executorId) {
    const executorId = catalogExecutorIdFromPatchValue(
      patch.changes.executorId,
      patch.changes.executorParams,
      availableExecutors,
    );
    return executorId === patch.changes.executorId
      ? patch
      : {
          ...patch,
          changes: {
            ...patch.changes,
            executorId,
          },
        };
  }

  return patch;
}

function catalogExecutorIdFromPatchValue(
  value: string,
  executorParams: Record<string, unknown> | undefined,
  availableExecutors: ExecutorCatalogEntry[],
): string {
  const displayValue = catalogExecutorIdFromDisplayValue(value, availableExecutors);
  if (displayValue !== value.trim()) return displayValue;
  return catalogExecutorIdFromShortRuntimeValue(
    displayValue,
    executorParams,
    availableExecutors,
  ) ?? displayValue;
}

function catalogExecutorIdFromDisplayValue(
  value: string,
  availableExecutors: ExecutorCatalogEntry[],
): string {
  const text = value.trim();
  const exact = availableExecutors.find((entry) => entry.executorId === text);
  if (exact) return exact.executorId;

  const matches = [...availableExecutors]
    .sort((left, right) => right.executorId.length - left.executorId.length)
    .filter((entry) => text.startsWith(entry.executorId));
  for (const entry of matches) {
    const suffix = text.slice(entry.executorId.length);
    if (isExecutorDisplaySuffix(suffix)) {
      return entry.executorId;
    }
  }
  return text;
}

function catalogExecutorIdFromShortRuntimeValue(
  value: string,
  executorParams: Record<string, unknown> | undefined,
  availableExecutors: ExecutorCatalogEntry[],
): string | undefined {
  const match = /^runtime-action:([^:]+)$/.exec(value);
  if (!match) return undefined;

  const instanceId = match[1];
  const candidates = availableExecutors.filter((entry) =>
    entry.executorId.startsWith(`runtime-action:${instanceId}:`),
  );
  if (candidates.length === 1) return candidates[0].executorId;

  const action = stringValue(executorParams?.action ?? executorParams?.engineAction);
  if (!action) return undefined;

  const actionMatches = candidates.filter((entry) =>
    executorMatchesAction(entry, action),
  );
  return actionMatches.length === 1 ? actionMatches[0].executorId : undefined;
}

function isExecutorDisplaySuffix(value: string): boolean {
  if (value.length === 0) return true;
  const suffix = value.trimStart();
  return /^:\s*action=/i.test(suffix) ||
    /^;\s*(action|instance|description)=/i.test(suffix) ||
    /^\[risk:/i.test(suffix) ||
    /^(action|instance|description)=/i.test(suffix);
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function stringArray(value: unknown): string[] {
  if (Array.isArray(value)) {
    return value
      .filter((entry): entry is string => typeof entry === "string" && entry.trim().length > 0)
      .map((entry) => entry.trim());
  }
  const single = stringValue(value);
  return single ? [single] : [];
}

function uniqueStrings(values: string[]): string[] {
  return [...new Set(values.map((value) => value.trim()).filter(Boolean))];
}

function integerValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isInteger(parsed) ? parsed : undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}

function removeUndefined<T extends Record<string, unknown>>(value: T): T {
  return Object.fromEntries(
    Object.entries(value).filter(([, entry]) => entry !== undefined),
  ) as T;
}

function compactJson(value: unknown): string {
  return JSON.stringify(value);
}

function nonEmptyArray<T>(values: T[]): T[] | undefined {
  return values.length > 0 ? values : undefined;
}

function hasEntries(value: Record<string, unknown>): boolean {
  return Object.keys(value).length > 0;
}

function sanitizeId(value: string): string {
  const sanitized = value.replace(/[^a-zA-Z0-9_-]+/g, "_");
  return sanitized.length > 0 ? sanitized : "unknown";
}

function normalizeComparable(value: unknown): string {
  return typeof value === "string"
    ? value.trim().toLowerCase().replace(/[^a-z0-9]+/g, "")
    : "";
}
