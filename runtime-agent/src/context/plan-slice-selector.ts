import type { LoadedScenario } from "../schemas/runtime.js";
import { contextIndexPlanHash } from "../workspace/context-index.js";
import type { RuntimeContextPolicy } from "./snapshot-reducer.js";

export function selectActivePlanSlice(input: {
  scenario: LoadedScenario;
  policy?: RuntimeContextPolicy;
}) {
  const plans = input.scenario.plans ?? [];
  if (plans.length === 0) {
    return undefined;
  }
  const mode = input.policy?.activePlanMode ?? "hash-and-goals";
  return plans.slice(0, 2).map((plan) => {
    if (mode === "full") {
      return {
        name: plan.name,
        sourcePath: plan.sourcePath,
        data: plan.data,
        body: plan.body,
      };
    }
    const goals = Array.isArray(plan.data.goals)
      ? plan.data.goals.filter((entry): entry is Record<string, unknown> =>
          Boolean(entry && typeof entry === "object" && !Array.isArray(entry)),
        )
      : [];
    return {
      planId: String(plan.data.planId ?? plan.name),
      name: plan.name,
      sourcePath: plan.sourcePath,
      contentHash: contextIndexPlanHash(input.scenario.contextIndex, plan),
      selectedGoals: goals.slice(0, 8).map((goal, index) => ({
        id: stringValue(goal.id ?? goal.goalId ?? goal.type) ?? `goal_${index + 1}`,
        type: stringValue(goal.type),
        title: stringValue(goal.title ?? goal.objective),
        subject: stringValue(goal.subject),
        priority: numberValue(goal.priority),
        trigger: compactRecord(goal.trigger),
        policyIds: collectPolicyIds(goal),
      })),
      policyIds: collectPolicyIds(plan.data),
    };
  });
}

function collectPolicyIds(record: Record<string, unknown>): string[] {
  const values = [
    record.policyId,
    record.policyPack,
    record.policyPackId,
    record.policy,
  ];
  const result: string[] = [];
  for (const value of values) {
    if (typeof value === "string" && value) {
      result.push(value);
    } else if (Array.isArray(value)) {
      result.push(...value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0));
    } else if (value && typeof value === "object" && !Array.isArray(value)) {
      const id = stringValue((value as Record<string, unknown>).id);
      if (id) result.push(id);
    }
  }
  return Array.from(new Set(result));
}

function compactRecord(value: unknown): Record<string, unknown> | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    return undefined;
  }
  const record = value as Record<string, unknown>;
  const result: Record<string, unknown> = {};
  for (const key of ["type", "eventTypes", "entityIds", "semanticKeys", "targetTypes"]) {
    const entry = record[key];
    if (typeof entry === "string" || typeof entry === "number" || typeof entry === "boolean") {
      result[key] = entry;
    } else if (Array.isArray(entry)) {
      result[key] = entry.filter((item) =>
        typeof item === "string" || typeof item === "number" || typeof item === "boolean",
      );
    }
  }
  return Object.keys(result).length > 0 ? result : undefined;
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function numberValue(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isFinite(parsed) ? parsed : undefined;
}
