import { promises as fs, type Dirent } from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";

import matter from "gray-matter";

import {
  agentContractSchema,
  type AgentEventSubscription,
  type AgentContract,
  type RawAgentEventSubscription,
  type RawFrontmatter,
} from "./agent-contract.js";

// ---------------------------------------------------------------------------
// Error types
// ---------------------------------------------------------------------------

export interface AgentMdLoadError {
  filePath: string;
  code: string;
  message: string;
  details?: Record<string, unknown>;
}

export interface LoadAgentContractsResult {
  contracts: AgentContract[];
  errors: AgentMdLoadError[];
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

function computeSha256(content: string): string {
  return createHash("sha256").update(content).digest("hex");
}

async function loadTextFile(filePath: string): Promise<string> {
  return fs.readFile(filePath, "utf8");
}

async function listEntries(dirPath: string): Promise<Dirent[]> {
  try {
    return (await fs.readdir(dirPath, { withFileTypes: true })).sort(
      (a, b) => a.name.localeCompare(b.name),
    );
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code === "ENOENT") {
      return [];
    }
    throw error;
  }
}

// ---------------------------------------------------------------------------
// Snake_case → camelCase mapping
// ---------------------------------------------------------------------------

function mapFrontmatterToContractInput(raw: RawFrontmatter): {
  inputPolicy: AgentContract["inputPolicy"];
  canUpdate: AgentContract["canUpdate"];
  failureStrategy: AgentContract["failureStrategy"];
  requiresReviewFor: string[];
  memoryScope: AgentContract["memoryScope"];
} {
  const inputs = raw.inputs && !Array.isArray(raw.inputs) ? raw.inputs : {};
  const legacyInputs = Array.isArray(raw.inputs)
    ? legacyInputPolicyFromTokens(raw.inputs)
    : undefined;
  return {
    inputPolicy: {
      worldState: inputs.world_state?.include ?? legacyInputs?.worldState ?? [],
      events: inputs.events?.include ?? legacyInputs?.events ?? [],
      eventSubscriptions: mapEventSubscriptions(raw, inputs),
      taskGoals: (inputs.task_goals?.include ?? legacyInputs?.taskGoals ?? "own") as AgentContract["inputPolicy"]["taskGoals"],
      executorCatalog: inputs.executor_catalog?.include ?? legacyInputs?.executorCatalog ?? [],
      memory: (inputs.memory?.scope ?? legacyInputs?.memory ?? "session") as AgentContract["inputPolicy"]["memory"],
    },
    canUpdate: {
      ownTaskGoals: raw.can_update?.own_task_goals ?? true,
      groupTaskGoals: raw.can_update?.group_task_goals ?? false,
      allTaskGoals: raw.can_update?.all_task_goals ?? false,
    },
    failureStrategy: (raw.failure_strategy ?? [
      "replan",
      "escalate",
    ]) as AgentContract["failureStrategy"],
    requiresReviewFor: raw.requires_review_for ?? [],
    memoryScope: (raw.memory?.scope ?? "session") as AgentContract["memoryScope"],
  };
}

function mapEventSubscriptions(
  raw: RawFrontmatter,
  inputs: Exclude<RawFrontmatter["inputs"], string[]>,
): AgentEventSubscription[] {
  const candidates = [
    ...(inputs?.events?.subscriptions ?? []),
    ...(inputs?.events?.event_subscriptions ?? []),
    ...(raw.event_subscriptions ?? []),
    ...(raw.eventSubscriptions ?? []),
  ];
  const mapped = candidates
    .map(mapEventSubscription)
    .filter((entry): entry is AgentEventSubscription => Boolean(entry));
  const bySignature = new Map<string, AgentEventSubscription>();
  for (const entry of mapped) {
    const signature = entry.id ?? JSON.stringify({
      eventTypes: entry.eventTypes,
      entityTypes: entry.entityTypes,
      sourceEntityTypes: entry.sourceEntityTypes,
      targetEntityTypes: entry.targetEntityTypes,
      phases: entry.phases,
      dedupeKey: entry.dedupeKey,
    });
    bySignature.set(signature, entry);
  }
  return Array.from(bySignature.values());
}

function mapEventSubscription(
  raw: RawAgentEventSubscription,
): AgentEventSubscription | undefined {
  const eventTypes = stringArray(raw.eventTypes ?? raw.event_types);
  if (eventTypes.length === 0) return undefined;
  return {
    id: nonEmptyString(raw.id),
    eventTypes,
    entityTypes: stringArray(raw.entityTypes ?? raw.entity_types),
    sourceEntityTypes: stringArray(raw.sourceEntityTypes ?? raw.source_entity_types),
    targetEntityTypes: stringArray(raw.targetEntityTypes ?? raw.target_entity_types),
    phases: stringArray(raw.phases),
    priority: nonNegativeInteger(raw.priority) ?? 50,
    debounceTicks: nonNegativeInteger(raw.debounceTicks ?? raw.debounce_ticks) ?? 1,
    dedupeKey: nonEmptyString(raw.dedupeKey ?? raw.dedupe_key),
    maxBatchSize: positiveInteger(raw.maxBatchSize ?? raw.max_batch_size) ?? 8,
  };
}

function legacyInputPolicyFromTokens(
  tokens: string[],
): Partial<AgentContract["inputPolicy"]> {
  const worldState: string[] = [];
  const events: string[] = [];
  const executorCatalog: string[] = [];
  let taskGoals: AgentContract["inputPolicy"]["taskGoals"] | undefined;
  let memory: AgentContract["inputPolicy"]["memory"] | undefined;

  const addUnique = (list: string[], value: string) => {
    if (!list.includes(value)) list.push(value);
  };

  for (const token of tokens) {
    const normalized = token.trim().toLowerCase();
    if (!normalized) continue;
    if (normalized.startsWith("world.events") || normalized === "recentevents") {
      addUnique(events, token);
      continue;
    }
    if (normalized.startsWith("world.") || normalized === "targets" || normalized === "platforms") {
      addUnique(worldState, token);
      continue;
    }
    if (normalized.includes("executor")) {
      addUnique(
        executorCatalog,
        normalized.includes("*") ||
          normalized.endsWith(".*") ||
          normalized === "executor_catalog" ||
          normalized === "executorcatalog"
          ? "*"
          : token,
      );
      continue;
    }
    if (normalized.includes("task_goal") || normalized.includes("taskgoal")) {
      taskGoals = normalized.includes("all")
        ? "all"
        : normalized.includes("group")
          ? "group"
          : normalized.includes("assigned")
            ? "assigned"
            : "own";
      continue;
    }
    if (normalized.includes("memory")) {
      memory = normalized.includes("none") ? "none" : "session";
      continue;
    }
    if (normalized.startsWith("proposal.")) {
      addUnique(events, token);
    }
  }

  return {
    worldState,
    events,
    executorCatalog,
    taskGoals,
    memory,
  };
}

function stringArray(value: unknown): string[] {
  if (!Array.isArray(value)) return [];
  return value
    .filter((entry): entry is string =>
      typeof entry === "string" && entry.trim().length > 0,
    )
    .map((entry) => entry.trim());
}

function nonEmptyString(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function nonNegativeInteger(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isInteger(parsed) && parsed >= 0 ? parsed : undefined;
}

function positiveInteger(value: unknown): number | undefined {
  const parsed = Number(value);
  return Number.isInteger(parsed) && parsed > 0 ? parsed : undefined;
}

function normalizeLegacyFrontmatter(raw: RawFrontmatter): RawFrontmatter {
  const agentId = raw.agent_id ?? raw.agentId;
  const role = raw.role;
  const kind = raw.kind;
  const authorityLevel =
    raw.authority_level ??
    raw.authorityLevel ??
    authorityLevelFromLegacyKind(kind, role);
  const outputs = normalizeOutputPolicy(raw.outputs, authorityLevel);

  return {
    ...raw,
    agent_id: agentId,
    display_name: raw.display_name ?? raw.displayName ?? agentId,
    authority_level: authorityLevel,
    mission_scope: raw.mission_scope ??
      raw.missionScope ??
      [raw.group, role, kind].filter((value): value is string =>
        typeof value === "string" && value.trim().length > 0,
      ),
    outputs,
  };
}

function authorityLevelFromLegacyKind(
  kind: string | undefined,
  role: string | undefined,
): string {
  const signature = `${kind ?? ""} ${role ?? ""}`.toLowerCase();
  if (signature.includes("reviewer") || signature.includes("dispatcher")) {
    return "supervisor";
  }
  if (signature.includes("coordinator")) {
    return "coordinator";
  }
  return "frontline";
}

function normalizeOutputPolicy(
  outputs: string[] | undefined,
  authorityLevel: string,
): string[] {
  const allowed = new Set([
    "task_goal.create",
    "task_goal.update",
    "task_goal.cancel",
  ]);
  const taskGoalOutputs = (outputs ?? []).filter((output) => allowed.has(output));
  if (taskGoalOutputs.length > 0) {
    return taskGoalOutputs;
  }
  return authorityLevel === "supervisor"
    ? ["task_goal.update", "task_goal.cancel"]
    : ["task_goal.create", "task_goal.update"];
}

function mapFrontmatterToContract(
  raw: RawFrontmatter,
  sourceFile: string,
  sourceHash: string,
  promptBody: string,
): AgentContract {
  const mapped = mapFrontmatterToContractInput(raw);

  return agentContractSchema.parse({
    agentId: raw.agent_id,
    factionId: raw.faction_id ?? raw.factionId,
    displayName: raw.display_name,
    authorityLevel: raw.authority_level,
    group: raw.group,
    missionScope: raw.mission_scope,
    inputPolicy: mapped.inputPolicy,
    outputPolicy: raw.outputs,
    canUpdate: mapped.canUpdate,
    requiresReviewFor: mapped.requiresReviewFor,
    failureStrategy: mapped.failureStrategy,
    memoryScope: mapped.memoryScope,
    sourceFile,
    sourceHash,
    promptBody,
  });
}

// ---------------------------------------------------------------------------
// Agent.md loading
// ---------------------------------------------------------------------------

async function loadAgentContract(
  agentPath: string,
): Promise<{ contract?: AgentContract; error?: AgentMdLoadError }> {
  let raw: string;
  try {
    raw = await loadTextFile(agentPath);
  } catch (err) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_read_error",
        message: `Failed to read agent file: ${(err as Error).message}`,
        details: { error: (err as Error).message },
      },
    };
  }

  const sourceHash = computeSha256(raw);

  let parsed: matter.GrayMatterFile<string>;
  try {
    parsed = matter(raw);
  } catch (err) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_parse_error",
        message: `Failed to parse frontmatter: ${(err as Error).message}`,
        details: { error: (err as Error).message },
      },
    };
  }

  const frontmatter = normalizeLegacyFrontmatter(parsed.data as RawFrontmatter);
  const promptBody = parsed.content.trim();

  // Validate required frontmatter fields before schema parsing
  if (!frontmatter.agent_id || typeof frontmatter.agent_id !== "string" || frontmatter.agent_id.trim().length === 0) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_missing_agent_id",
        message: `Agent file is missing required field: agent_id`,
        details: { missingField: "agent_id" },
      },
    };
  }

  if (!frontmatter.authority_level) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_missing_authority_level",
        message: `Agent file ${frontmatter.agent_id} is missing required field: authority_level`,
        details: { missingField: "authority_level" },
      },
    };
  }

  const validLevels = ["frontline", "coordinator", "supervisor", "human_required"];
  if (!validLevels.includes(frontmatter.authority_level)) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_invalid_authority_level",
        message: `Agent ${frontmatter.agent_id} has invalid authority_level: "${frontmatter.authority_level}". Must be one of: ${validLevels.join(", ")}`,
        details: {
          field: "authority_level",
          value: frontmatter.authority_level,
          allowed: validLevels,
        },
      },
    };
  }

  if (!frontmatter.outputs || !Array.isArray(frontmatter.outputs) || frontmatter.outputs.length === 0) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_missing_outputs",
        message: `Agent ${frontmatter.agent_id} is missing required field: outputs`,
        details: { missingField: "outputs" },
      },
    };
  }

  if (!promptBody || promptBody.length === 0) {
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_empty_body",
        message: `Agent ${frontmatter.agent_id} has empty prompt body`,
        details: { issue: "empty_body" },
      },
    };
  }

  try {
    const contract = mapFrontmatterToContract(
      frontmatter,
      agentPath,
      sourceHash,
      promptBody,
    );
    return { contract };
  } catch (err) {
    const zodError = err as { issues?: Array<{ path: (string | number)[]; message: string }> };
    if (zodError.issues) {
      return {
        error: {
          filePath: agentPath,
          code: "agent_md_schema_invalid",
          message: `Agent ${frontmatter.agent_id ?? agentPath} has invalid schema: ${zodError.issues.map((i) => `${i.path.join(".")}: ${i.message}`).join("; ")}`,
          details: {
            issues: zodError.issues,
            agentId: frontmatter.agent_id,
          },
        },
      };
    }
    return {
      error: {
        filePath: agentPath,
        code: "agent_md_validation_error",
        message: `Agent ${frontmatter.agent_id ?? agentPath} validation failed: ${(err as Error).message}`,
        details: { error: (err as Error).message },
      },
    };
  }
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

// Load all AgentContract files from a workspace .agents/ directory.
// Scans .agents subdirs and .md files, parses frontmatter using gray-matter,
// maps snake_case to camelCase, computes SHA-256 source hash,
// and assembles the prompt body.
export async function loadAgentContracts(
  workspacePath: string,
): Promise<LoadAgentContractsResult> {
  const agentsPath = path.join(workspacePath, ".agents");
  const entries = await listEntries(agentsPath);

  if (entries.length === 0) {
    return { contracts: [], errors: [] };
  }

  const results: LoadAgentContractsResult = { contracts: [], errors: [] };

  for (const entry of entries) {
    const fullPath = path.join(workspacePath, ".agents", entry.name);
    let agentPath: string;

    if (entry.isDirectory()) {
      agentPath = path.join(fullPath, "agent.md");
    } else if (entry.isFile() && entry.name.endsWith(".md")) {
      agentPath = fullPath;
    } else {
      continue;
    }

    // Check if file exists
    try {
      await fs.stat(agentPath);
    } catch {
      continue;
    }

    const result = await loadAgentContract(agentPath);
    if (result.contract) {
      results.contracts.push(result.contract);
    }
    if (result.error) {
      results.errors.push(result.error);
    }
  }

  return results;
}

// Load a single Agent.md file into an AgentContract.
// Useful for testing individual files.
export async function loadSingleAgentContract(
  filePath: string,
): Promise<{ contract?: AgentContract; error?: AgentMdLoadError }> {
  return loadAgentContract(filePath);
}
