import { writeFile } from "node:fs/promises";
import path from "node:path";
import type { LoadedScenario, RuntimeSnapshot } from "../schemas/runtime.js";

// ---------------------------------------------------------------------------
// InitModule — one-time scenario analysis via LLM
// ---------------------------------------------------------------------------

export interface InitResult {
  toolMdWritten: boolean;
  memoryMdWritten: boolean;
  toolContent: string;
  memoryContent: string;
}

export class InitModule {
  #workspaceRoot: string;
  #llmRunner: InitLlmRunner;

  constructor(workspaceRoot: string, llmRunner: InitLlmRunner) {
    this.#workspaceRoot = workspaceRoot;
    this.#llmRunner = llmRunner;
  }

  /**
   * Initialize a scenario: extract entity data from snapshot, call LLM to
   * generate tool.md and memory.md, write them to the workspace directory.
   */
  async initialize(
    scenario: LoadedScenario,
    snapshot: RuntimeSnapshot,
  ): Promise<InitResult> {
    const entities = extractEntities(snapshot);
    const prompt = buildInitPrompt(scenario, entities, snapshot);

    const raw = await this.#llmRunner.runInitTask(prompt);
    const parsed = parseInitResponse(raw);

    const toolPath = path.join(scenario.workspacePath, "tools.md");
    const memoryPath = path.join(scenario.workspacePath, "memory.md");

    // Write tool.md
    const toolContent = formatToolMd(parsed.tool);
    await writeFile(toolPath, toolContent, "utf-8");

    // Write memory.md
    const memoryContent = formatMemoryMd(parsed.memory);
    await writeFile(memoryPath, memoryContent, "utf-8");

    return {
      toolMdWritten: true,
      memoryMdWritten: true,
      toolContent,
      memoryContent,
    };
  }
}

// ---------------------------------------------------------------------------
// LLM runner interface
// ---------------------------------------------------------------------------

export interface InitLlmRunner {
  runInitTask(prompt: string): Promise<string>;
}

// ---------------------------------------------------------------------------
// Entity extraction from snapshot
// ---------------------------------------------------------------------------

export interface ExtractedEntity {
  type: string;
  instanceId: string;
  label: string;
  capabilities: string[];
  parentId: string | null;
  children: Array<{ type: string; count: number; instanceId: string }>;
  equipment: string;
  position: { lon: number; lat: number; hgt: number };
  iffcode: string;
}

function extractEntities(snapshot: RuntimeSnapshot): ExtractedEntity[] {
  const platforms = (snapshot.platforms ?? []) as Record<string, unknown>[];
  const resources = (snapshot.resourceState ?? []) as Record<string, unknown>[];

  // Build resource map by agentId
  const resourceMap = new Map<string, Record<string, unknown>>();
  for (const r of resources) {
    const aid = String(r.agentId ?? r.id ?? "");
    if (aid) resourceMap.set(aid, r);
  }

  return platforms.map((p) => ({
    type: String(p.agentKey ?? p.label ?? p.type ?? "unknown"),
    instanceId: String(p.agentId ?? p.id ?? ""),
    label: String(p.instanceName ?? p.agentName ?? p.displayName ?? p.label ?? p.agentId ?? p.id ?? "—"),
    capabilities: Array.isArray(p.capabilities) ? p.capabilities.map(String) : [],
    parentId: String(p.parentAgentId ?? p.parentId ?? p.mountParentId ?? "") || null,
    children: extractChildren(p),
    equipment: String(p.agentKey ?? p.equipmentType ?? ""),
    position: extractPosition(p),
    iffcode: String(p.iffcode ?? p.group ?? p.team ?? p.side ?? ""),
  }));
}

function extractChildren(p: Record<string, unknown>): Array<{ type: string; count: number; instanceId: string }> {
  // Children may be listed as child platforms or as ammunition entries
  const children: Array<{ type: string; count: number; instanceId: string }> = [];

  // Check resourceState for ammunition
  const res = p as Record<string, unknown>;
  const ammo = (res.ammunition ?? res.ammo ?? {}) as Record<string, number>;
  for (const [key, count] of Object.entries(ammo)) {
    if (typeof count === "number" && count > 0) {
      children.push({ type: key, count, instanceId: `${res.agentId ?? res.id}_${key}` });
    }
  }

  // Check child platforms (nested entities)
  const childPlatforms = (res.children ?? res.childPlatforms ?? res.mounted ?? []) as Array<Record<string, unknown>>;
  for (const child of childPlatforms) {
    children.push({
      type: String(child.agentKey ?? child.label ?? "unknown"),
      count: 1,
      instanceId: String(child.agentId ?? child.id ?? ""),
    });
  }

  return children;
}

function extractPosition(p: Record<string, unknown>) {
  const pos = (p.position ?? p.location ?? {}) as Record<string, unknown>;
  return {
    lon: Number(pos.lon ?? pos.longitude ?? 0),
    lat: Number(pos.lat ?? pos.latitude ?? 0),
    hgt: Number(pos.hgt ?? pos.height ?? pos.alt ?? pos.altitude ?? 0),
  };
}

// ---------------------------------------------------------------------------
// Prompt builder
// ---------------------------------------------------------------------------

function buildInitPrompt(
  _scenario: LoadedScenario,
  entities: ExtractedEntity[],
  _snapshot: RuntimeSnapshot,
): string {
  const entityList = entities
    .map((e) => {
      const children = e.children.length > 0
        ? `\n    Children: ${e.children.map((c) => `${c.type} x${c.count} [${c.instanceId}]`).join(", ")}`
        : "";
      const caps = e.capabilities.length > 0
        ? `\n    Capabilities: ${e.capabilities.join(", ")}`
        : "";
      const eq = e.equipment ? `\n    Equipment: ${e.equipment}` : "";
      return (
        `- ${e.label} [${e.instanceId}] (type: ${e.type})` +
        `\n    IFF/side: ${e.iffcode || "unknown"}` +
        `\n    Position: lon=${e.position.lon} lat=${e.position.lat} hgt=${e.position.hgt}` +
        `${eq}${caps}${children}`
      );
    })
    .join("\n\n");

  // Build parent-child relationships
  const relationships = entities
    .filter((e) => e.children.length > 0)
    .map((e) => {
      const parent = entities.find((p) => p.children.some((c) => c.instanceId === e.instanceId));
      return parent
        ? `${parent.label} [${parent.instanceId}] carries ${e.label} [${e.instanceId}]`
        : `${e.label} [${e.instanceId}] is a top-level entity`;
    })
    .join("\n");

  return `You are analyzing a military/civilian simulation scenario to extract entity capabilities for a fast decision executor.

## Entities Detected

${entityList}

## Entity Relationships

${relationships}

## Task

Generate TWO YAML documents:

### 1. tool.md — Entity Action Catalog
For each unique entity TYPE, list the actions it can perform. Use this format:

\`\`\`yaml
entities:
  - type: "<entity-type-name>"
    instanceIds: ["<id1>", "<id2>"]
    actions:
      - name: "<action-name>"
        params: { key: value }
        trigger: "<when-to-execute>"
        resources: { resource_type: { min: N } }
\`\`\`

Triggers can be: "plan-goal:<goal-id>", "target-detected", "on-event:<event-type>", "always".
Actions include only actions exposed by the current entity action catalog, such as Heading, Speed, Height, ASSIGN_HANDLE_AGENTS, wTWpSCUl, DropPayload, etc.

### 2. memory.md — Entity Relationships & State
Record entity parent-child relationships and initial state:

\`\`\`yaml
entityRelations:
  <parent-instanceId>:
    parent: null|<parent-id>
    children:
      - type: "<weapon/resource-type>"
        count: N
        instanceIds: ["<child-id>"]

phaseHistory:
  current: "init"
  transitions: []

pendingGoals: []
\`\`\`

Return ONLY the two YAML sections separated by "---TOOL---" and "---MEMORY---" markers.
Output raw YAML inside markdown code fences. Do not add any other text.`;
}

// ---------------------------------------------------------------------------
// Response parser
// ---------------------------------------------------------------------------

interface ParsedInitResponse {
  tool: string;
  memory: string;
}

function parseInitResponse(raw: string): ParsedInitResponse {
  let toolContent = "";
  let memoryContent = "";

  // Try parsing with markers
  const toolMarker = "---TOOL---";
  const memoryMarker = "---MEMORY---";

  const toolIdx = raw.indexOf(toolMarker);
  const memoryIdx = raw.indexOf(memoryMarker);

  if (toolIdx >= 0 && memoryIdx >= 0) {
    toolContent = raw
      .slice(toolIdx + toolMarker.length, memoryIdx)
      .replace(/```ya?ml\s*/gi, "")
      .replace(/```\s*/g, "")
      .trim();
    memoryContent = raw
      .slice(memoryIdx + memoryMarker.length)
      .replace(/```ya?ml\s*/gi, "")
      .replace(/```\s*/g, "")
      .trim();
    return { tool: toolContent, memory: memoryContent };
  }

  // Fallback: try to find two YAML blocks
  const yamlBlocks = raw.match(/```ya?ml\s*\n([\s\S]*?)```/g);
  if (yamlBlocks && yamlBlocks.length >= 2) {
    toolContent = yamlBlocks[0].replace(/```ya?ml\s*/g, "").replace(/```\s*/g, "").trim();
    memoryContent = yamlBlocks[1].replace(/```ya?ml\s*/g, "").replace(/```\s*/g, "").trim();
    return { tool: toolContent, memory: memoryContent };
  }

  // Last resort: split on first "entities:" for tool, remainder for memory
  const entitiesIdx = raw.indexOf("entities:");
  const entityRelIdx = raw.indexOf("entityRelations:");
  if (entitiesIdx >= 0 && entityRelIdx > entitiesIdx) {
    toolContent = raw.slice(entitiesIdx, entityRelIdx).trim();
    memoryContent = raw.slice(entityRelIdx).trim();
    return { tool: toolContent, memory: memoryContent };
  }

  throw new Error("Failed to parse init response: could not find tool.md or memory.md content");
}

// ---------------------------------------------------------------------------
// Formatters
// ---------------------------------------------------------------------------

function formatToolMd(content: string): string {
  return `# Entity Action Catalog\n# Auto-generated by InitModule — do not edit manually\n# Edit and re-run init to regenerate\n\n${content}\n`;
}

function formatMemoryMd(content: string): string {
  return `# Entity Relationships & State\n# Auto-generated by InitModule — do not edit manually\n# Edit and re-run init to regenerate\n\n${content}\n`;
}
