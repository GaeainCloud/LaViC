import type { AgentSpec } from "../schemas/agent-spec.js";
import type { LoadedScenario } from "../schemas/runtime.js";

type DomainMatchRule = {
  agentIds?: string[];
  agentIdIncludes?: string[];
  roles?: string[];
  roleIncludes?: string[];
  kinds?: string[];
  kindIncludes?: string[];
};

export function firstPlanData(scenario: LoadedScenario | undefined): Record<string, unknown> {
  return scenario?.plans?.[0]?.data ?? {};
}

export function domainRuntimeConfig(scenario: LoadedScenario | undefined): Record<string, unknown> {
  const data = firstPlanData(scenario);
  const direct = recordValue(data.domainRuntime);
  if (direct) return direct;
  const domain = recordValue(data.domain);
  return domain ?? {};
}

export function domainProfile(scenario: LoadedScenario | undefined): string | undefined {
  const config = domainRuntimeConfig(scenario);
  const profile = stringValue(config.profile ?? config.name ?? firstPlanData(scenario).domainProfile);
  return profile?.toLowerCase();
}

export function hasDomainProfile(scenario: LoadedScenario | undefined, profile: string): boolean {
  return domainProfile(scenario) === profile.toLowerCase();
}

export function domainSection(
  scenario: LoadedScenario,
  section: string,
): Record<string, unknown> {
  return recordValue(domainRuntimeConfig(scenario)[section]) ?? {};
}

export function domainStringArray(
  scenario: LoadedScenario,
  section: string,
  key: string,
): string[] {
  return stringArray(domainSection(scenario, section)[key]);
}

export function configuredAgentLines(input: {
  scenario: LoadedScenario;
  agent: AgentSpec;
  section: string;
  key: string;
}): string[] {
  const collection = domainSection(input.scenario, input.section)[input.key];
  const rules = Array.isArray(collection) ? collection : [];
  for (const entry of rules) {
    const rule = recordValue(entry);
    if (!rule) continue;
    const match = recordValue(rule.match) ?? {};
    if (!agentMatchesRule(input.agent, match)) continue;
    const lines = stringArray(rule.lines ?? rule.value);
    if (lines.length > 0) return lines;
  }
  return [];
}

export function configuredAgentValue(input: {
  scenario: LoadedScenario;
  agent: AgentSpec;
  section: string;
  key: string;
  valueKey?: string;
}): string | undefined {
  const collection = domainSection(input.scenario, input.section)[input.key];
  const rules = Array.isArray(collection) ? collection : [];
  for (const entry of rules) {
    const rule = recordValue(entry);
    if (!rule) continue;
    const match = recordValue(rule.match) ?? {};
    if (!agentMatchesRule(input.agent, match)) continue;
    const value = stringValue(rule[input.valueKey ?? "value"] ?? rule.type);
    if (value) return value;
  }
  return undefined;
}

export function recordValue(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

export function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((entry): entry is string => typeof entry === "string" && entry.length > 0)
    : [];
}

export function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.length > 0 ? value : undefined;
}

function agentMatchesRule(agent: AgentSpec, rawRule: Record<string, unknown>): boolean {
  const rule = rawRule as DomainMatchRule;
  if (stringArray(rule.agentIds).length > 0 && !stringArray(rule.agentIds).includes(agent.agentId)) {
    return false;
  }
  if (stringArray(rule.roles).length > 0 && !stringArray(rule.roles).includes(agent.role)) {
    return false;
  }
  if (stringArray(rule.kinds).length > 0 && !stringArray(rule.kinds).includes(agent.kind)) {
    return false;
  }

  const agentId = agent.agentId.toLowerCase();
  const role = agent.role.toLowerCase();
  const kind = agent.kind.toLowerCase();
  if (
    stringArray(rule.agentIdIncludes).length > 0 &&
    !stringArray(rule.agentIdIncludes).some((entry) => agentId.includes(entry.toLowerCase()))
  ) {
    return false;
  }
  if (
    stringArray(rule.roleIncludes).length > 0 &&
    !stringArray(rule.roleIncludes).some((entry) => role.includes(entry.toLowerCase()))
  ) {
    return false;
  }
  if (
    stringArray(rule.kindIncludes).length > 0 &&
    !stringArray(rule.kindIncludes).some((entry) => kind.includes(entry.toLowerCase()))
  ) {
    return false;
  }

  return true;
}
