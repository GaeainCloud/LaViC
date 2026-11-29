import { createHash } from "node:crypto";
import path from "node:path";

import type { LoadedPlan } from "../schemas/runtime.js";
import { deterministicStringify } from "../prompt/prompt-fingerprint.js";

export interface ContextDocRef {
  id: string;
  sourcePath: string;
  content: string;
  contentHash: string;
  chars: number;
}

export interface ScenarioContextIndex {
  workspacePath: string;
  recordSig: string;
  stableRules: {
    agents?: ContextDocRef;
    soul?: ContextDocRef;
    user?: ContextDocRef;
    scenario?: ContextDocRef;
    tools?: ContextDocRef;
    memory?: ContextDocRef;
  };
  plans: Record<string, ContextDocRef>;
  versionHash: string;
}

export function createContextDocRef(input: {
  id: string;
  sourcePath: string;
  content: string;
}): ContextDocRef | undefined {
  const content = normalizeDocContent(input.content);
  if (!content) {
    return undefined;
  }
  return {
    id: input.id,
    sourcePath: input.sourcePath,
    content,
    contentHash: hashText(content),
    chars: content.length,
  };
}

export function buildScenarioContextIndex(input: {
  workspacePath: string;
  recordSig: string;
  rules: {
    agents?: string;
    soul?: string;
    user?: string;
    scenario?: string;
    tools?: string;
    memory?: string;
  };
  plans?: LoadedPlan[];
}): ScenarioContextIndex {
  const stableRules = {
    agents: createContextDocRef({
      id: "agents",
      sourcePath: path.join(input.workspacePath, "AGENTS.md"),
      content: input.rules.agents ?? "",
    }),
    soul: createContextDocRef({
      id: "soul",
      sourcePath: path.join(input.workspacePath, "soul.md"),
      content: input.rules.soul ?? "",
    }),
    user: createContextDocRef({
      id: "user",
      sourcePath: path.join(input.workspacePath, "user.md"),
      content: input.rules.user ?? "",
    }),
    scenario: createContextDocRef({
      id: "scenario",
      sourcePath: path.join(input.workspacePath, "scenario.md"),
      content: input.rules.scenario ?? "",
    }),
    tools: createContextDocRef({
      id: "tools",
      sourcePath: path.join(input.workspacePath, "tools.md"),
      content: input.rules.tools ?? "",
    }),
    memory: createContextDocRef({
      id: "memory",
      sourcePath: path.join(input.workspacePath, "memory.md"),
      content: input.rules.memory ?? "",
    }),
  };

  const plans: Record<string, ContextDocRef> = {};
  for (const plan of input.plans ?? []) {
    const key = planKey(plan);
    const ref = createContextDocRef({
      id: `plan:${key}`,
      sourcePath: plan.sourcePath,
      content: [
        deterministicStringify(plan.data),
        normalizeDocContent(plan.body),
      ].join("\n\n"),
    });
    if (ref) {
      plans[key] = ref;
    }
  }

  return {
    workspacePath: input.workspacePath,
    recordSig: input.recordSig,
    stableRules,
    plans,
    versionHash: hashText(deterministicStringify({
      workspacePath: input.workspacePath,
      recordSig: input.recordSig,
      stableRules: Object.fromEntries(
        Object.entries(stableRules).map(([key, ref]) => [key, ref?.contentHash ?? ""]),
      ),
      plans: Object.fromEntries(
        Object.entries(plans).map(([key, ref]) => [key, ref.contentHash]),
      ),
    })),
  };
}

export function contextIndexPlanHash(
  index: ScenarioContextIndex | undefined,
  plan: LoadedPlan,
): string {
  return index?.plans[planKey(plan)]?.contentHash ??
    hashText(deterministicStringify({ data: plan.data, body: normalizeDocContent(plan.body) }));
}

function planKey(plan: LoadedPlan): string {
  return String(plan.data.planId ?? plan.name);
}

function normalizeDocContent(content: string): string {
  return content.replace(/\r\n/g, "\n").trim();
}

function hashText(content: string): string {
  return createHash("sha256").update(content).digest("hex");
}
