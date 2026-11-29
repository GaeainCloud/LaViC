import type { AgentContract } from "../agents/agent-contract.js";
import type { AuthorityLevel } from "../agents/agent-contract.js";
import type {
  TaskGoal,
  TaskGoalPatch,
} from "./task-goal-types.js";
import type {
  ExecutorCatalogEntry,
} from "./executor-catalog.js";

// ---------------------------------------------------------------------------
// Permission types
// ---------------------------------------------------------------------------

export interface ApprovalTaskPayload {
  approvalType:
    | "task_goal_out_of_scope"
    | "insufficient_authority"
    | "high_risk_executor"
    | "conflict_unresolved"
    | "stale_context";
  agentRunId: string;
  requestingAgentId: string;
  requiredAuthority: AuthorityLevel;
  taskGoalPatch: TaskGoalPatch;
  worldSnapshotHash: string;
  taskGoalGraphRevision: number;
  executorCatalogVersion: string;
  agentContractHash: string;
  reason: string;
  options: Array<"approve" | "reject" | "redirect_to_supervisor" | "request_replan">;
}

export type PermissionDecision =
  | { status: "allowed" }
  | { status: "redirect"; requiredAuthority: AuthorityLevel; reason: string }
  | { status: "human_required"; reason: string; taskPayload: ApprovalTaskPayload }
  | { status: "rejected"; reason: string };

// ---------------------------------------------------------------------------
// PermissionArbiter context
// ---------------------------------------------------------------------------

export interface PermissionContext {
  agentRunId: string;
  worldSnapshotHash: string;
  taskGoalGraphRevision: number;
  executorCatalogVersion: string;
  tickId?: number;
  catalogExecutor?: ExecutorCatalogEntry;
}

// ---------------------------------------------------------------------------
// Authority level ordering
// ---------------------------------------------------------------------------

const AUTHORITY_ORDER: Record<AuthorityLevel, number> = {
  frontline: 0,
  coordinator: 1,
  supervisor: 2,
  human_required: 3,
};

function authorityLevel(value: AuthorityLevel): number {
  return AUTHORITY_ORDER[value] ?? -1;
}

// ---------------------------------------------------------------------------
// PermissionArbiter
// ---------------------------------------------------------------------------

export class PermissionArbiter {
  evaluate(
    agent: AgentContract,
    patch: TaskGoalPatch,
    existingGoal: TaskGoal | undefined,
    context: PermissionContext,
  ): PermissionDecision {
    // 1. Check outputPolicy allows this operation
    if (!agent.outputPolicy.includes(`task_goal.${patch.op}` as never)) {
      return {
        status: "rejected",
        reason: `Agent ${agent.agentId} outputPolicy does not allow ${patch.op}`,
      };
    }

    // Resolve target goal's owner/group for update/cancel
    if (patch.op === "update" || patch.op === "cancel") {
      if (!existingGoal) {
        return {
          status: "rejected",
          reason: `Target TaskGoal ${patch.taskGoalId} not found`,
        };
      }

      // Check owner permissions
      const isOwner = existingGoal.ownerAgentId === agent.agentId;
      const isSameGroup = existingGoal.group && agent.group ? existingGoal.group === agent.group : false;

      // create operations: agent creates for themselves
      if (patch.op === "update") {
        if (isOwner) {
          if (!agent.canUpdate.ownTaskGoals) {
            return this.#humanRequired(agent, patch, context, "cannot_update_own");
          }
        } else if (isSameGroup) {
          if (agent.canUpdate.groupTaskGoals) {
            // Coordinator can update group
            // OK
          } else {
            // Frontline updating other owner's group goal -> redirect to coordinator
            if (agent.authorityLevel === "frontline") {
              return {
                status: "redirect",
                requiredAuthority: "coordinator",
                reason: `Agent ${agent.agentId} (frontline) cannot update other owner's goal in group ${existingGoal.group}`,
              };
            }
            // `groupTaskGoals: false` is an explicit role boundary.  Sending
            // the proposal to a human would mutate the existing goal into
            // waiting_approval even though its owner created a valid goal and
            // no review policy requested approval.  Keep the owner's goal
            // intact and reject the cross-owner update instead.
            return {
              status: "rejected",
              reason: `Agent ${agent.agentId} cannot update another owner's goal in group ${existingGoal.group}`,
            };
          }
        } else {
          // Cross group
          if (agent.canUpdate.allTaskGoals || agent.authorityLevel === "supervisor") {
            // Supervisor can update cross-group
          } else if (agent.authorityLevel === "coordinator") {
            return {
              status: "redirect",
              requiredAuthority: "supervisor",
              reason: `Coordinator ${agent.agentId} cannot update cross-group goal`,
            };
          } else {
            return {
              status: "redirect",
              requiredAuthority: "supervisor",
              reason: `Agent ${agent.agentId} cannot update cross-group goal`,
            };
          }
        }
      }

      if (patch.op === "cancel") {
        if (!isOwner && agent.canUpdate.groupTaskGoals && isSameGroup) {
          // Coordinator can cancel group goals
        } else if (!isOwner && agent.canUpdate.allTaskGoals) {
          // Supervisor can cancel any
        } else if (!isOwner) {
          return {
            status: "redirect",
            requiredAuthority: agent.authorityLevel === "frontline" ? "coordinator" : "supervisor",
            reason: `Agent ${agent.agentId} cannot cancel another owner's TaskGoal`,
          };
        }
      }
    }

    // 2. Check mission scope
    if (patch.op === "create") {
      const ownsGoal = patch.ownerAgentId === agent.agentId;
      const staysInAgentGroup = !patch.group || !agent.group || patch.group === agent.group;
      const structuredMilestone = patch.kind === "milestone" &&
        Boolean(patch.contribution) &&
        Boolean(patch.successCriteria.stageGate) &&
        typeof patch.successCriteria.stageGate === "object";
      // A sealed coordination milestone is the structural parent of a bounded
      // action batch. It carries no executor and cannot dispatch anything by
      // itself, so its authority comes from ownership/group binding and its
      // aggregate contract rather than literal natural-language scope terms.
      const structuredCoordinationMilestone = patch.kind === "milestone" &&
        patch.executorId === "" &&
        Boolean(patch.coordinationGroupId) &&
        patch.decompositionStatus === "sealed" &&
        Boolean(patch.executionMode) &&
        Boolean(patch.completionPolicy) &&
        (patch.executionMode !== "parallel" || Boolean(patch.maxConcurrency));
      // Executable actions are authorized from their structured binding.  The
      // executor catalog and the downstream faction guard are the authority
      // source; natural-language objective wording is only a fallback for
      // unbound/generic proposals.
      const structuredAction = (patch.kind ?? "action") === "action" &&
        Boolean(patch.executorId) &&
        context.catalogExecutor?.executorId === patch.executorId &&
        context.catalogExecutor.availability === "available";
      const structurallyAuthorized = ownsGoal && staysInAgentGroup &&
        (structuredMilestone || structuredCoordinationMilestone || structuredAction);
      const objectiveLower = this.#normalizeScopeText(patch.objective);
      const groupLower = patch.group ? this.#normalizeScopeText(patch.group) : undefined;
      const agentGroupLower = agent.group ? this.#normalizeScopeText(agent.group) : undefined;
      const inScope = agent.missionScope.some((scope) => {
        const scopeNormalized = this.#normalizeScopeText(scope);
        return objectiveLower.includes(scopeNormalized) ||
          scopeNormalized.includes(objectiveLower) ||
          Boolean(
            groupLower &&
              agentGroupLower &&
              groupLower === agentGroupLower &&
              scopeNormalized === groupLower,
          );
      });
      // Relax: allow create if missionScope includes "*" or loosely matches
      const hasWildcard = agent.missionScope.some((s) => s === "*" || s === "all");
      if (!structurallyAuthorized && !inScope && !hasWildcard) {
        return this.#humanRequired(agent, patch, context, `objective_out_of_scope`);
      }
    }

    // 3. Check executor risk level
    if (context.catalogExecutor?.contract?.requiresApproval) {
      return this.#humanRequired(agent, patch, context, "high_risk_executor");
    }
    if (context.catalogExecutor && context.catalogExecutor.riskLevel === "high") {
      if (
        agent.requiresReviewFor.includes("high_risk_executor") ||
        agent.requiresReviewFor.some((r) => r === "*" || r === "all")
      ) {
        return this.#humanRequired(agent, patch, context, "high_risk_executor");
      }
    }

    // 4. Stale context check (simplified — real impl would compare hashes)
    // For now, this is a placeholder that always allows

    return { status: "allowed" };
  }

  // -------------------------------------------------------------------------
  // Private helpers
  // -------------------------------------------------------------------------

  #normalizeScopeText(value: string): string {
    return value.toLowerCase().replace(/[_-]/g, " ");
  }

  #humanRequired(
    agent: AgentContract,
    patch: TaskGoalPatch,
    context: PermissionContext,
    reason: string,
  ): PermissionDecision {
    const payload: ApprovalTaskPayload = {
      approvalType: reason === "high_risk_executor"
        ? "high_risk_executor"
        : reason === "objective_out_of_scope"
        ? "task_goal_out_of_scope"
        : "insufficient_authority",
      agentRunId: context.agentRunId,
      requestingAgentId: agent.agentId,
      requiredAuthority: "human_required",
      taskGoalPatch: patch,
      worldSnapshotHash: context.worldSnapshotHash,
      taskGoalGraphRevision: context.taskGoalGraphRevision,
      executorCatalogVersion: context.executorCatalogVersion,
      agentContractHash: agent.sourceHash,
      reason,
      options: ["approve", "reject", "redirect_to_supervisor", "request_replan"],
    };

    return {
      status: "human_required",
      reason: `Human approval required: ${reason}`,
      taskPayload: payload,
    };
  }
}
