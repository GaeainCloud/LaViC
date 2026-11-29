import { promises as fs } from "node:fs";
import path from "node:path";
import { createHash } from "node:crypto";

import matter from "gray-matter";

import { agentSpecSchema } from "../schemas/agent-spec.js";
import {
  loadedScenarioSchema,
  loadedPlanSchema,
  loadedWorkflowSchema,
  workspaceRuntimeSchema,
  type WorkspaceRuntime,
  type LoadedScenario,
  type LoadedPlan,
  type LoadedWorkflow,
} from "../schemas/runtime.js";
import { buildScenarioContextIndex } from "./context-index.js";

type LoadScenarioInput = {
  recordSig: string;
  workspacePath: string;
};

async function loadTextFile(filePath: string): Promise<string> {
  return fs.readFile(filePath, "utf8");
}

async function listFiles(dirPath: string): Promise<string[]> {
  try {
    const entries = await fs.readdir(dirPath, { withFileTypes: true });
    return entries
      .filter((entry) => entry.isFile())
      .map((entry) => path.join(dirPath, entry.name))
      .sort();
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code === "ENOENT") {
      return [];
    }
    throw error;
  }
}

async function listEntries(dirPath: string) {
  try {
    return (await fs.readdir(dirPath, { withFileTypes: true })).sort((left, right) =>
      left.name.localeCompare(right.name),
    );
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code === "ENOENT") {
      return [];
    }
    throw error;
  }
}

async function loadOptionalTextFile(filePath: string): Promise<string> {
  try {
    return await loadTextFile(filePath);
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code === "ENOENT") {
      return "";
    }
    throw error;
  }
}

function parseWorkflow(workflowPath: string, body: string): LoadedWorkflow {
  const agentRefs = Array.from(
    body.matchAll(/ref:\s+(.+?\.md)\s*$/gm),
    (match) => match[1].trim(),
  );

  return loadedWorkflowSchema.parse({
    name: path.basename(workflowPath),
    sourcePath: workflowPath,
    body,
    agentRefs,
  });
}

function parsePlan(planPath: string, raw: string): LoadedPlan {
  const parsed = matter(raw);
  return loadedPlanSchema.parse({
    name: path.basename(planPath),
    sourcePath: planPath,
    body: parsed.content.trim(),
    data: parsed.data,
  });
}

async function loadAgentSpec(
  agentPath: string,
  sharedContext: {
    soul: string;
    user: string;
    tools: string;
    memory: string;
  },
  options: {
    legacyPromptCompat: boolean;
  },
) {
  const stat = await fs.stat(agentPath);
  const resolvedAgentPath = stat.isDirectory()
    ? path.join(agentPath, "agent.md")
    : agentPath;
  const raw = await loadTextFile(resolvedAgentPath);
  const parsed = matter(raw);
  const agentPrompt = `# Agent\n${parsed.content.trim()}`;
  const promptParts = options.legacyPromptCompat
    ? [
        sharedContext.soul ? `# Soul\n${sharedContext.soul.trim()}` : "",
        sharedContext.user ? `# User\n${sharedContext.user.trim()}` : "",
        sharedContext.tools ? `# Tools\n${sharedContext.tools.trim()}` : "",
        sharedContext.memory ? `# Memory\n${sharedContext.memory.trim()}` : "",
        agentPrompt,
      ].filter((part) => part.length > 0)
    : [agentPrompt];

  return agentSpecSchema.parse({
    ...parsed.data,
    agentId: parsed.data.agentId ?? parsed.data.agent_id,
    kind: parsed.data.kind ?? (parsed.data.authority_level === "supervisor" ? "coordinator" :
      parsed.data.authority_level === "frontline" ? "tactic" : "custom"),
    role: parsed.data.role ?? parsed.data.display_name ?? parsed.data.agent_id,
    soul: sharedContext.soul.trim(),
    user: sharedContext.user.trim(),
    tools: sharedContext.tools.trim(),
    memory: sharedContext.memory.trim(),
    prompt: promptParts.join("\n\n"),
    sourcePath: resolvedAgentPath,
  });
}

export async function loadScenarioWorkspace(
  input: LoadScenarioInput,
): Promise<LoadedScenario> {
  const runtimePath = path.join(input.workspacePath, "runtime.json");
  const runtimeText = await loadOptionalTextFile(runtimePath);
  // Agent-contract workspaces from the faction runtime contain roles but no legacy runtime.json.
  // Supply only orchestration defaults; the original AgentLoop/TaskGoal implementation remains in charge.
  const runtime = workspaceRuntimeSchema.parse(runtimeText ? {
    recordSig: input.recordSig,
    ...JSON.parse(runtimeText),
  } : {
    recordSig: input.recordSig,
    decisionArchitecture: "legacy",
    taskGoal: { decisionLoop: "task_goal", todoSourceMode: "task_goal_executor",
      globalPlanningEnabled: true, eventDriven: { enabled: true } },
    slowDecision: { enabled: true, todoEnabled: true },
    promptEnvelope: { enabled: true }, scenarioContextIndex: { enabled: true },
    contextPolicy: { enabled: true },
  });
  const initialRules = {
    agents: await loadOptionalTextFile(path.join(input.workspacePath, "AGENTS.md")),
    soul: await loadOptionalTextFile(path.join(input.workspacePath, "soul.md")),
    tools: await loadOptionalTextFile(path.join(input.workspacePath, "tools.md")),
    scenario:
      (await loadOptionalTextFile(path.join(input.workspacePath, "scenario.md"))) ||
      (await loadOptionalTextFile(path.join(input.workspacePath, "user.md"))),
    memory: await loadOptionalTextFile(path.join(input.workspacePath, "memory.md")),
    user: await loadOptionalTextFile(path.join(input.workspacePath, "user.md")),
  };
  const sharedContext = {
    soul: initialRules.soul,
    user: initialRules.user || initialRules.scenario,
    tools: initialRules.tools,
    memory: initialRules.memory,
  };
  const agentEntries = await listEntries(path.join(input.workspacePath, ".agents"));
  const workflowPaths = await listFiles(
    path.join(input.workspacePath, ".workflows"),
  );
  const planPaths = [
    ...(await listFiles(path.join(input.workspacePath, "plans"))),
    ...(await listFiles(path.join(input.workspacePath, ".plans"))),
  ];
  const agents = await Promise.all(
    agentEntries.map((entry) =>
      loadAgentSpec(path.join(input.workspacePath, ".agents", entry.name), sharedContext, {
        legacyPromptCompat: legacyAgentPromptCompat(runtime),
      }),
    ),
  );
  const explicitWorkflows = await Promise.all(
    workflowPaths.map(async (workflowPath) =>
      parseWorkflow(workflowPath, await loadTextFile(workflowPath)),
    ),
  );
  const plans = await Promise.all(
    planPaths.map(async (planPath) => parsePlan(planPath, await loadTextFile(planPath))),
  );
  const workflows =
    explicitWorkflows.length > 0
      ? explicitWorkflows
      : [
          loadedWorkflowSchema.parse({
            name: "default",
            sourcePath: "builtin:default",
            body: "default staged runtime workflow",
            agentRefs: agents.map((agent) => agent.agentId),
          }),
        ];
  const rules = {
    ...initialRules,
    agents:
      initialRules.agents ||
      agents
        .map((agent) => `- ${agent.agentId}: ${agent.role}`)
        .join("\n"),
  };
  const contextIndex = buildScenarioContextIndex({
    workspacePath: input.workspacePath,
    recordSig: input.recordSig,
    rules,
    plans,
  });
  const workspaceVersion = createHash("sha256").update(JSON.stringify({
    runtime,
    rules,
    agents: agents.map((agent) => ({
      agentId: agent.agentId,
      kind: agent.kind,
      role: agent.role,
      group: agent.group,
      inputs: agent.inputs,
      outputs: agent.outputs,
      prompt: agent.prompt,
      sourcePath: path.relative(input.workspacePath, agent.sourcePath),
    })),
    workflows: workflows.map((workflow) => ({
      name: workflow.name,
      body: workflow.body,
      agentRefs: workflow.agentRefs,
    })),
    plans: plans.map((plan) => ({ name: plan.name, body: plan.body, data: plan.data })),
  })).digest("hex");

  const agentIds = new Set(agents.map((agent) => agent.agentId));
  for (const workflow of workflows) {
    for (const agentRef of workflow.agentRefs) {
      const fileName = path.basename(agentRef, ".md");
      const referencedAgent = agents.find(
        (agent) =>
          path.basename(agent.sourcePath, ".md") === fileName ||
          agent.agentId === fileName,
      );
      if (!referencedAgent || !agentIds.has(referencedAgent.agentId)) {
        throw new Error(
          `workflow ${workflow.name} references unknown agent ${agentRef}`,
        );
      }
    }
  }

  return loadedScenarioSchema.parse({
    recordSig: input.recordSig,
    workspacePath: input.workspacePath,
    workspaceVersion,
    runtime,
    rules,
    agents,
    workflows,
    plans,
    contextIndex,
  }) as LoadedScenario;
}

function legacyAgentPromptCompat(runtime: WorkspaceRuntime): boolean {
  const contextIndexEnabled = envBoolean(
    "RUNTIME_AGENT_CONTEXT_INDEX_ENABLED",
    runtime.scenarioContextIndex?.enabled === true,
  );
  if (!contextIndexEnabled) {
    return true;
  }
  return envBoolean(
    "RUNTIME_AGENT_CONTEXT_INDEX_LEGACY_AGENT_PROMPT_COMPAT",
    runtime.scenarioContextIndex?.legacyAgentPromptCompat !== false,
  );
}

function envBoolean(name: string, fallback: boolean): boolean {
  const value = process.env[name];
  if (value === undefined) {
    return fallback;
  }
  return value === "1" || value.toLowerCase() === "true";
}
