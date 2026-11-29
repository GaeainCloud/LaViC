export type GlobalGoalConclusionOutcome = "succeeded" | "partial" | "failed";

export interface AgentGlobalGoalConclusion {
  outcome: GlobalGoalConclusionOutcome;
  reason: string;
  summary: string;
  assessment: string[];
  remainingWork: string[];
  evidenceRefs: string[];
}

export interface GlobalGoalExecutionReport {
  reportId: string;
  globalGoalId: string;
  objective: string;
  outcome: GlobalGoalConclusionOutcome;
  reason: string;
  summary: string;
  assessedByAgentId: string;
  agentRunId: string;
  authority: "agent_assessment" | "runtime_evidence";
  tickId: number;
  worldSnapshotHash?: string;
  snapshotRef?: string;
  createdAt: string;
  taskGoals: {
    total: number;
    actions: number;
    milestones: number;
    succeeded: number;
    cancelled: number;
    unresolved: number;
    completedTaskGoalIds: string[];
    unresolvedTaskGoalIds: string[];
  };
  execution: {
    commandCount: number;
    succeeded: number;
    replanRequired: number;
    offTarget: number;
    failed: number;
  };
  remainingTargets: Array<{
    targetId: string;
    targetName?: string;
    targetRole?: string;
    discoveryStatus?: string;
    lastUpdateTick?: number;
  }>;
  assessment: string[];
  remainingWork: string[];
  evidenceRefs: string[];
}

export function parseAgentGlobalGoalConclusion(value: unknown):
  | { ok: true; conclusion?: AgentGlobalGoalConclusion }
  | { ok: false; error: string } {
  if (value === undefined || value === null) return { ok: true };
  if (!isRecord(value)) return { ok: false, error: "conclusion must be an object or null" };
  const outcome = stringValue(value.outcome);
  if (!outcome || !["succeeded", "partial", "failed"].includes(outcome)) {
    return { ok: false, error: "conclusion.outcome must be succeeded, partial, or failed" };
  }
  const reason = boundedString(value.reason, 2_000);
  const summary = boundedString(value.summary, 8_000);
  if (!reason || !summary) {
    return { ok: false, error: "conclusion.reason and conclusion.summary are required" };
  }
  const assessment = boundedStringArray(value.assessment, 16, 1_000);
  const remainingWork = boundedStringArray(value.remainingWork, 32, 1_000);
  const evidenceRefs = boundedStringArray(value.evidenceRefs, 64, 1_000);
  if (!assessment.ok || !remainingWork.ok || !evidenceRefs.ok) {
    return { ok: false, error: "conclusion arrays contain invalid or oversized values" };
  }
  return {
    ok: true,
    conclusion: {
      outcome: outcome as GlobalGoalConclusionOutcome,
      reason,
      summary,
      assessment: assessment.values,
      remainingWork: remainingWork.values,
      evidenceRefs: evidenceRefs.values,
    },
  };
}

function boundedString(value: unknown, maxLength: number): string | undefined {
  const text = stringValue(value);
  return text && text.length <= maxLength ? text : undefined;
}

function boundedStringArray(
  value: unknown,
  maxItems: number,
  maxLength: number,
): { ok: boolean; values: string[] } {
  if (value === undefined) return { ok: true, values: [] };
  if (!Array.isArray(value) || value.length > maxItems) return { ok: false, values: [] };
  const values = value.map((entry) => boundedString(entry, maxLength));
  return values.every((entry): entry is string => Boolean(entry))
    ? { ok: true, values }
    : { ok: false, values: [] };
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0 ? value.trim() : undefined;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return Boolean(value && typeof value === "object" && !Array.isArray(value));
}
