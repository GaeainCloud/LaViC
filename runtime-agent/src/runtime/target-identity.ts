export type RuntimeTargetRole =
  | "fire_control_radar"
  | "engagement_control"
  | "long_range_launcher"
  | "short_range_air_defense"
  | "air_defense_support"
  | "airfield_fixed_target"
  | "incoming_weapon"
  | "other"
  | "unknown";

export type ObservedTargetIdentity = {
  identityStatus: "resolved" | "unknown";
  identitySource?: "observed_instance_metadata";
  identityRevision?: string;
  targetName?: string;
  targetType?: string;
  targetRole: RuntimeTargetRole;
  semanticTags: string[];
};

/**
 * Resolves only non-operational instance identity. Callers must invoke this
 * after a faction-owned sensor has observed the exact engine targetId.
 */
export function resolveObservedTargetIdentity(
  metadata: Record<string, unknown> | undefined,
): ObservedTargetIdentity {
  if (!metadata) {
    return { identityStatus: "unknown", targetRole: "unknown", semanticTags: [] };
  }

  const label = text(metadata.label);
  const targetName = firstText(
    metadata.agentNameI18n,
    metadata.agentName,
    metadata.displayName,
    metadata.instanceName,
    label,
  );
  const targetType = firstText(
    metadata.agentKeyword,
    metadata.agentType,
    metadata.entityType,
    metadata.agentKey,
    metadata.type,
    metadata.dynamicKind,
  );
  const semanticTags = label
    ? unique(label.split(";").map((part) => part.trim()).filter(Boolean))
    : [];
  const identityRevision = firstText(
    metadata.entityRevision,
    metadata.revision,
    metadata.version,
  );
  const hasIdentity = Boolean(targetName || targetType || semanticTags.length > 0);
  if (!hasIdentity) {
    return { identityStatus: "unknown", targetRole: "unknown", semanticTags: [] };
  }

  return {
    identityStatus: "resolved",
    identitySource: "observed_instance_metadata",
    identityRevision,
    targetName,
    targetType,
    targetRole: classifyRuntimeTargetRole({
      semanticTags,
      targetType,
      targetName,
    }),
    semanticTags,
  };
}

export function classifyRuntimeTargetRole(input: {
  semanticTags?: string[];
  targetType?: string;
  targetName?: string;
}): RuntimeTargetRole {
  const tags = (input.semanticTags ?? []).map(normalize);
  const structured = tags.join(" ");
  const type = normalize(input.targetType);
  const name = normalize(input.targetName);
  const all = `${structured} ${type} ${name}`.trim();

  // Specific command and sensor nodes take precedence over broad SAM tags.
  if (hasAny(all, [
    "patriot radar", "fire control radar", "firecontrolradar", "an mpq", "anmpq",
    "火控雷达", "相控阵雷达",
  ]) || (has(all, "radar") && has(all, "emitter"))) {
    return "fire_control_radar";
  }
  if (hasAny(all, [
    "patriot ecs", "engagement control", "engagementcontrol", "c2 node", "c2node",
    "交战控制", "指挥控制",
  ])) {
    return "engagement_control";
  }
  if (hasAny(all, [
    "airfield point defense", "airfieldpointdefense", "sam short range", "samshortrange",
    "m167", "vulcan", "sky sword", "skysword", "tc 1", "tc1", "aaa",
    "近程防空", "点防御", "捷羚",
  ])) {
    return "short_range_air_defense";
  }
  if (hasAny(all, [
    "patriot launcher", "m901", "long range launcher", "longrangelauncher", "远程防空发射",
  ]) || (has(all, "sam long range") && has(all, "launcher"))) {
    return "long_range_launcher";
  }
  if (hasAny(all, [
    "patriot power", "power node", "powernode", "epp", "电源节点", "电源车",
  ])) {
    return "air_defense_support";
  }
  if (hasAny(all, [
    "airfield objective", "airfieldobjective", "static target", "statictarget",
    "机场固定目标", "固定目标",
  ])) {
    return "airfield_fixed_target";
  }
  if (hasAny(all, ["missile", "weapon", "导弹", "来袭弹"])) {
    return "incoming_weapon";
  }
  return "other";
}

function firstText(...values: unknown[]): string | undefined {
  for (const value of values) {
    const result = text(value);
    if (result) return result;
  }
  return undefined;
}

function text(value: unknown): string | undefined {
  if (typeof value !== "string" && typeof value !== "number") return undefined;
  const result = String(value).trim();
  return result && result !== "0" ? result : undefined;
}

function normalize(value: unknown): string {
  return typeof value === "string"
    ? value.trim().toLowerCase().replace(/[_\-;:/]+/g, " ").replace(/\s+/g, " ")
    : "";
}

function has(value: string, token: string): boolean {
  return value.includes(token);
}

function hasAny(value: string, tokens: string[]): boolean {
  return tokens.some((token) => has(value, token));
}

function unique(values: string[]): string[] {
  return [...new Set(values)];
}
