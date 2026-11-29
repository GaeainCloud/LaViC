import { z } from "zod";

const blackboardViewSchema = z.object({
  include: z.array(z.string().min(1)).default([]),
  exclude: z.array(z.string().min(1)).default([]),
});

const agentInputTokensSchema = z.preprocess(
  (value) => normalizeAgentInputs(value),
  z.array(z.string().min(1)).default([]),
);

export const agentKindSchema = z.enum([
  "state",
  "tactic",
  "coordinator",
  "reviewer",
  "dispatcher",
  "custom",
]);

export const agentSpecSchema = z.object({
  agentId: z.string().min(1),
  kind: agentKindSchema,
  role: z.string().min(1),
  group: z.string().min(1).optional(),
  tickHz: z.number().positive().default(1),
  priority: z.number().int().default(50),
  capabilities: z.array(z.string().min(1)).default([]),
  inputs: agentInputTokensSchema,
  outputs: z.array(z.string().min(1)).default([]),
  reviewChain: z.array(z.string().min(1)).default([]),
  policyPacks: z.array(z.string().min(1)).default([]),
  dispatchableActions: z.array(z.string().min(1)).default([]),
  allowedCommands: z.array(z.string().min(1)).default([]),
  requiredScopes: z.array(z.string().min(1)).default([]),
  blackboardView: blackboardViewSchema.default({
    include: [],
    exclude: [],
  }),
  soul: z.string().default(""),
  user: z.string().default(""),
  tools: z.string().default(""),
  memory: z.string().default(""),
  prompt: z.string().min(1),
  sourcePath: z.string().min(1),
});

export type AgentKind = z.infer<typeof agentKindSchema>;
export type AgentSpec = z.infer<typeof agentSpecSchema>;

function normalizeAgentInputs(value: unknown): string[] {
  if (Array.isArray(value)) {
    return uniqueStrings(value.filter((entry): entry is string =>
      typeof entry === "string" && entry.trim().length > 0,
    ));
  }
  if (!value || typeof value !== "object") {
    return [];
  }
  const record = value as Record<string, unknown>;
  const tokens: string[] = [];
  for (const entry of includeArray(record.world_state)) {
    tokens.push(entry.startsWith("world.") ? entry : `world.${entry}`);
  }
  const eventIncludes = includeArray(record.events);
  if (eventIncludes.length > 0) {
    tokens.push("world.events");
    for (const entry of eventIncludes) {
      tokens.push(entry.startsWith("world.") ? entry : `world.events.${entry}`);
    }
  }
  const taskGoals = includeString(record.task_goals);
  if (taskGoals) {
    tokens.push(taskGoals.startsWith("task_goal.") ? taskGoals : `task_goal.${taskGoals}`);
  }
  for (const entry of includeArray(record.executor_catalog)) {
    tokens.push(entry === "*" ? "executor_catalog.*" : entry);
  }
  const memory = scopeString(record.memory);
  if (memory) {
    tokens.push(`memory.${memory}`);
  }
  return uniqueStrings(tokens);
}

function includeArray(value: unknown): string[] {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    return [];
  }
  const include = (value as Record<string, unknown>).include;
  if (!Array.isArray(include)) return [];
  return include.filter((entry): entry is string =>
    typeof entry === "string" && entry.trim().length > 0,
  ).map((entry) => entry.trim());
}

function includeString(value: unknown): string | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    return undefined;
  }
  const include = (value as Record<string, unknown>).include;
  return typeof include === "string" && include.trim().length > 0
    ? include.trim()
    : undefined;
}

function scopeString(value: unknown): string | undefined {
  if (!value || typeof value !== "object" || Array.isArray(value)) {
    return undefined;
  }
  const scope = (value as Record<string, unknown>).scope;
  return typeof scope === "string" && scope.trim().length > 0
    ? scope.trim()
    : undefined;
}

function uniqueStrings(values: string[]): string[] {
  const seen = new Set<string>();
  const result: string[] = [];
  for (const value of values) {
    const trimmed = value.trim();
    if (!trimmed || seen.has(trimmed)) continue;
    seen.add(trimmed);
    result.push(trimmed);
  }
  return result;
}
