import type { PromptSection } from "../llm/prompt-builder.js";

const TASK_GOAL_SECTION_TITLES = [
  "Final Global Goal (operator objective; preserve its intent)",
  "Final Mission Goal (authoritative; do not change its criteria or scope)",
  "Event Trigger",
  "TaskGoal Trigger",
  "Current TaskGoals",
  "Current World State",
  "Recent Events",
  "Available Executors",
  "Session Memory",
  "Output",
] as const;

type TaskGoalSectionTitle = typeof TASK_GOAL_SECTION_TITLES[number];

type ParsedPromptBlock = {
  title?: TaskGoalSectionTitle;
  text: string;
};

export type TaskGoalPromptSplit = {
  stableSections: PromptSection[];
  dynamicPayload: string;
  stats: {
    stableSectionTitles: string[];
    dynamicSectionTitles: string[];
    outputDynamicValuesFound: boolean;
  };
};

const DYNAMIC_SECTION_TITLES = new Set<TaskGoalSectionTitle>([
  "Final Global Goal (operator objective; preserve its intent)",
  "Final Mission Goal (authoritative; do not change its criteria or scope)",
  "Event Trigger",
  "TaskGoal Trigger",
  "Current TaskGoals",
  "Current World State",
  "Recent Events",
  "Session Memory",
]);

const SECTION_HEADING_PATTERN = new RegExp(
  `^# (${TASK_GOAL_SECTION_TITLES.map(escapeRegExp).join("|")})$`,
  "gm",
);

const OUTPUT_DYNAMIC_FIELDS = [
  "parentGlobalGoalId",
  "sourceAgentRunId",
] as const;

export function splitTaskGoalPromptForCache(prompt: string): TaskGoalPromptSplit {
  const agentContractSections: PromptSection[] = [];
  const availableExecutorSections: PromptSection[] = [];
  const outputContractSections: PromptSection[] = [];
  const dynamicBlocks: string[] = [];
  const dynamicSectionTitles: string[] = [];
  let outputDynamicValues: Record<string, string> = {};

  for (const block of parseTaskGoalPromptBlocks(prompt)) {
    if (!block.text.trim()) {
      continue;
    }
    if (!block.title) {
      agentContractSections.push({ title: "TaskGoal Agent Contract", content: block.text });
      continue;
    }
    if (DYNAMIC_SECTION_TITLES.has(block.title)) {
      dynamicBlocks.push(block.text);
      dynamicSectionTitles.push(block.title);
      continue;
    }
    if (block.title === "Available Executors") {
      availableExecutorSections.push({ title: "TaskGoal Available Executors", content: block.text });
      continue;
    }
    if (block.title === "Output") {
      const sanitized = sanitizeOutputBlock(block.text);
      outputContractSections.push({ title: "TaskGoal Output Contract", content: sanitized.text });
      outputDynamicValues = sanitized.dynamicValues;
      continue;
    }
    dynamicBlocks.push(block.text);
    dynamicSectionTitles.push(block.title);
  }

  if (Object.keys(outputDynamicValues).length > 0) {
    dynamicBlocks.push([
      "# TaskGoal Output Dynamic Values",
      "Use these concrete values for any matching placeholders in the stable output contract.",
      JSON.stringify(outputDynamicValues, null, 2),
    ].join("\n"));
    dynamicSectionTitles.push("TaskGoal Output Dynamic Values");
  }

  const stableSections = [
    ...availableExecutorSections,
    ...outputContractSections,
    ...agentContractSections,
  ];
  const stableSectionTitles = [
    ...availableExecutorSections.map(() => "Available Executors"),
    ...outputContractSections.map(() => "Output"),
    ...agentContractSections.map(() => "TaskGoal Agent Contract"),
  ];

  return {
    stableSections,
    dynamicPayload: dynamicBlocks.join("\n\n").trim(),
    stats: {
      stableSectionTitles,
      dynamicSectionTitles,
      outputDynamicValuesFound: Object.keys(outputDynamicValues).length > 0,
    },
  };
}

function parseTaskGoalPromptBlocks(prompt: string): ParsedPromptBlock[] {
  const matches = [...prompt.matchAll(SECTION_HEADING_PATTERN)];
  if (matches.length === 0) {
    return [{ text: prompt }];
  }

  const blocks: ParsedPromptBlock[] = [];
  const firstHeadingIndex = matches[0].index ?? 0;
  if (firstHeadingIndex > 0) {
    blocks.push({ text: prompt.slice(0, firstHeadingIndex).trim() });
  }

  for (const [index, match] of matches.entries()) {
    const start = match.index ?? 0;
    const end = matches[index + 1]?.index ?? prompt.length;
    blocks.push({
      title: match[1] as TaskGoalSectionTitle,
      text: prompt.slice(start, end).trim(),
    });
  }

  return blocks;
}

function sanitizeOutputBlock(text: string): {
  text: string;
  dynamicValues: Record<string, string>;
} {
  let sanitized = text;
  const dynamicValues: Record<string, string> = {};
  for (const field of OUTPUT_DYNAMIC_FIELDS) {
    const value = jsonStringFieldValue(text, field);
    if (value !== undefined) {
      dynamicValues[field] = value;
      sanitized = replaceJsonStringFieldValue(
        sanitized,
        field,
        `<current ${field}>`,
      );
    }
  }
  if (Object.keys(dynamicValues).length > 0) {
    sanitized = [
      sanitized,
      "Use the concrete values from the dynamic payload's `TaskGoal Output Dynamic Values` block for placeholder fields.",
    ].join("\n\n");
  }
  return { text: sanitized, dynamicValues };
}

function jsonStringFieldValue(text: string, field: string): string | undefined {
  const match = new RegExp(`"${escapeRegExp(field)}"\\s*:\\s*"((?:\\\\.|[^"\\\\])*)"`).exec(text);
  if (!match) {
    return undefined;
  }
  try {
    return JSON.parse(`"${match[1]}"`) as string;
  } catch {
    return match[1];
  }
}

function replaceJsonStringFieldValue(text: string, field: string, value: string): string {
  return text.replace(
    new RegExp(`("${escapeRegExp(field)}"\\s*:\\s*)"((?:\\\\.|[^"\\\\])*)"`, "g"),
    `$1${JSON.stringify(value)}`,
  );
}

function escapeRegExp(value: string): string {
  return value.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}
