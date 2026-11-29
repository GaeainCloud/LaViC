import type { FastExecutor, RuntimeActionBinding } from "./fast-executor.js";
import {
  forestFireActionDisplay,
  forestFireEntityDisplay,
  type ForestFireActionDisplay,
} from "./domain-catalogs/forest-fire-executor-display.js";

export type ExecutorDisplayQuality = "exact" | "derived" | "fallback";

export type ExecutorDisplayModel = {
  executorId: string;
  rawExecutorId: string;
  entityId?: string;
  entityName: string;
  entityType: string;
  entityTypeLabel: string;
  actionKey: string;
  actionLabel: string;
  actionDescription?: string;
  capabilityCategory: string;
  sideLabel?: string;
  locationText?: string;
  statusLabel: string;
  currentTaskLabel: string;
  targetLabel?: string;
  groupLabel: string;
  isUserFacing: boolean;
  quality: ExecutorDisplayQuality;
  missingFields: string[];
  title: string;
  subtitle: string;
  raw: unknown;
};

export type NormalizeExecutorDisplayInput = {
  executor: FastExecutor;
  platform?: Record<string, unknown>;
  domainProfile?: string;
  statusLabel?: string;
  currentTaskLabel?: string;
  targetLabel?: string;
  raw?: unknown;
};

const SYSTEM_ACTION_DISPLAY: Record<string, ForestFireActionDisplay> = {
  "action-dispatcher": {
    actionLabel: "系统命令分发器",
    actionDescription: "将 runtime-agent 决策命令分发到控制面",
    capabilityCategory: "系统分发",
    groupLabel: "系统执行器",
    isUserFacing: true,
    priority: "normal",
  },
  "flight-profile-executor": {
    actionLabel: "飞行剖面执行器",
    actionDescription: "为飞行平台生成基础飞行控制命令",
    capabilityCategory: "飞行控制",
    groupLabel: "系统执行器",
    isUserFacing: true,
    priority: "normal",
  },
  "target-binding-executor": {
    actionLabel: "目标绑定执行器",
    actionDescription: "将任务目标绑定到可用执行资源",
    capabilityCategory: "目标分配",
    groupLabel: "系统执行器",
    isUserFacing: true,
    priority: "normal",
  },
  "todo-executor": {
    actionLabel: "TODO 调度执行器",
    actionDescription: "执行已分配的 TODO 任务",
    capabilityCategory: "任务调度",
    groupLabel: "系统执行器",
    isUserFacing: true,
    priority: "normal",
  },
  "safety-guard": {
    actionLabel: "安全检查执行器",
    actionDescription: "拦截不满足安全条件的执行请求",
    capabilityCategory: "安全校验",
    groupLabel: "系统执行器",
    isUserFacing: true,
    priority: "normal",
  },
  "air-strike-legacy": {
    actionLabel: "传统打击执行器",
    actionDescription: "兼容旧版打击链路",
    capabilityCategory: "兼容执行",
    groupLabel: "系统执行器",
    isUserFacing: false,
    priority: "low",
  },
};

const GENERIC_ACTION_DISPLAY: Record<string, ForestFireActionDisplay> = {
  NewHeading: {
    actionLabel: "执行航点",
    actionDescription: "指令平台飞往单个航点",
    capabilityCategory: "航路控制",
    groupLabel: "飞行平台",
    isUserFacing: true,
    priority: "normal",
  },
  setAircraftSpeedHeadingHeight: {
    actionLabel: "调整飞行速度/航向/高度",
    actionDescription: "控制飞行平台速度、航向和高度",
    capabilityCategory: "飞行控制",
    groupLabel: "飞行平台",
    isUserFacing: true,
    priority: "normal",
  },
};

export function normalizeExecutorDisplay(
  input: NormalizeExecutorDisplayInput,
): ExecutorDisplayModel {
  const executor = input.executor;
  const binding = executor.runtimeBinding;
  const executorId = stringValue(executor.executorId) || "unknown-executor";
  const actionKey = firstNonEmpty([
    binding?.actionKeyword,
    binding?.actionKey,
    executorId,
  ]) ?? executorId;
  const rawAction = objectRecord(binding?.rawAction) ?? {};
  const forestFireDisplayEnabled = input.domainProfile === "forest-fire";
  const actionDisplay = SYSTEM_ACTION_DISPLAY[actionKey] ??
    (forestFireDisplayEnabled ? forestFireActionDisplay(actionKey) : undefined) ??
    GENERIC_ACTION_DISPLAY[actionKey];
  const entityId = firstNonEmpty([
    binding?.instanceId,
    stringValue(input.platform?.agentId),
    stringValue(input.platform?.id),
    executorId,
  ]);
  const entityDisplay = forestFireDisplayEnabled
    ? forestFireEntityDisplay({
        entityId,
        label: input.platform?.label ?? binding?.instanceLabel,
        displayName: input.platform?.displayName,
        agentName: input.platform?.agentName ?? input.platform?.name,
        role: input.platform?.role ?? input.platform?.type,
        executorId,
      })
    : undefined;

  const missingFields: string[] = [];
  const isSystemExecutor = !binding;
  const rawEntityName = firstNonEmpty([
    stringValue(input.platform?.displayName),
    stringValue(input.platform?.agentName),
    stringValue(input.platform?.name),
    stringValue(input.platform?.label),
    binding?.instanceLabel,
  ]);
  const entityName = entityDisplay?.entityName ??
    (isSystemExecutor && actionDisplay ? actionDisplay.actionLabel : undefined) ??
    rawEntityName ??
    `未知执行器 ${shortToken(executorId)}`;
  if (!entityDisplay && !rawEntityName && !(isSystemExecutor && actionDisplay)) {
    missingFields.push("entityName");
  }

  const entityType = entityDisplay?.entityType ??
    (isSystemExecutor && actionDisplay ? "system_executor" : deriveEntityType(input.platform, binding, executorId));
  const entityTypeLabel = entityDisplay?.entityTypeLabel ?? entityTypeLabelFor(entityType, input.domainProfile);
  if (!entityDisplay && entityType === "unknown_executor") missingFields.push("entityType");

  const explicitLabel = explicitActionLabel(binding, rawAction);
  const actionLabel = actionDisplay?.actionLabel ?? explicitLabel ?? prettifyKey(actionKey);
  if (!actionDisplay && !explicitLabel) missingFields.push("actionLabel");

  const capabilityCategory =
    actionDisplay?.capabilityCategory ?? deriveCapabilityCategory(actionKey, binding, executorId);
  if (!actionDisplay && capabilityCategory === "未分类动作") missingFields.push("capabilityCategory");

  const sideLabel = sideLabelFrom(input.platform);
  const locationText = locationTextFrom(input.platform);
  const statusLabel = input.statusLabel || "可用";
  const currentTaskLabel = input.currentTaskLabel || "空闲";
  const isUserFacing = actionDisplay?.isUserFacing ?? !isMaintenanceLike(actionKey);
  const groupLabel =
    !isUserFacing && actionDisplay?.groupLabel
      ? actionDisplay.groupLabel
      : entityDisplay?.groupLabel ??
        actionDisplay?.groupLabel ??
        (executor.runtimeBinding ? entityTypeLabel : "系统执行器");
  const quality = displayQuality({
    actionExact: Boolean(actionDisplay),
    entityExact: Boolean(entityDisplay),
    hasRawEntityName: Boolean(rawEntityName || (isSystemExecutor && actionDisplay)),
    hasRawActionLabel: Boolean(explicitLabel),
    missingFields,
  });

  return validateExecutorDisplay({
    executorId,
    rawExecutorId: executorId,
    entityId,
    entityName,
    entityType,
    entityTypeLabel,
    actionKey,
    actionLabel,
    actionDescription: actionDisplay?.actionDescription,
    capabilityCategory,
    sideLabel,
    locationText,
    statusLabel,
    currentTaskLabel,
    targetLabel: input.targetLabel,
    groupLabel,
    isUserFacing,
    quality,
    missingFields,
    title: entityName,
    subtitle: [capabilityCategory, actionLabel].filter(Boolean).join(" · "),
    raw: input.raw ?? {
      executorId,
      runtimeBinding: binding,
      platform: input.platform,
    },
  });
}

export function validateExecutorDisplay(display: ExecutorDisplayModel): ExecutorDisplayModel {
  const missing = new Set(display.missingFields);
  if (!display.title) missing.add("title");
  if (!display.subtitle) missing.add("subtitle");
  if (!display.groupLabel) missing.add("groupLabel");
  if (!display.statusLabel) missing.add("statusLabel");
  if (!display.quality) missing.add("quality");
  if (!display.raw) missing.add("raw");
  const missingFields = Array.from(missing);
  return {
    ...display,
    title: display.title || `未知执行器 ${shortToken(display.executorId)}`,
    subtitle: display.subtitle || `${display.capabilityCategory || "未分类动作"} · ${display.actionKey}`,
    groupLabel: display.groupLabel || "未分类/需补充元数据",
    statusLabel: display.statusLabel || "状态未知",
    currentTaskLabel: display.currentTaskLabel || "空闲",
    capabilityCategory: display.capabilityCategory || "未分类动作",
    actionLabel: display.actionLabel || display.actionKey || "未知动作",
    entityName: display.entityName || `未知执行器 ${shortToken(display.executorId)}`,
    entityType: display.entityType || "unknown_executor",
    entityTypeLabel: display.entityTypeLabel || "未知执行器",
    quality: missingFields.length > 0 && display.quality !== "exact" ? "fallback" : display.quality,
    missingFields,
    raw: display.raw ?? { executorId: display.executorId },
  };
}

function displayQuality(input: {
  actionExact: boolean;
  entityExact: boolean;
  hasRawEntityName: boolean;
  hasRawActionLabel: boolean;
  missingFields: string[];
}): ExecutorDisplayQuality {
  if (input.missingFields.length > 0) return "fallback";
  if (input.actionExact && (input.entityExact || input.hasRawEntityName)) return "exact";
  if (input.actionExact || input.entityExact || input.hasRawActionLabel || input.hasRawEntityName) return "derived";
  return "fallback";
}

function explicitActionLabel(
  binding: RuntimeActionBinding | undefined,
  rawAction: Record<string, unknown>,
): string | undefined {
  return firstNonEmpty([
    stringValue(rawAction.axnNameI18n),
    stringValue(rawAction.actionNameI18n),
    stringValue(rawAction.nameI18n),
    binding?.actionName,
    stringValue(rawAction.displayName),
    stringValue(rawAction.name),
    stringValue(rawAction.axnName),
  ]);
}

function deriveCapabilityCategory(
  actionKey: string,
  binding: RuntimeActionBinding | undefined,
  executorId: string,
): string {
  const source = [actionKey, binding?.dynamicKind, binding?.source, executorId]
    .filter(Boolean)
    .join(" ")
    .toLowerCase();
  if (source.includes("speed") || source.includes("heading") || source.includes("flight")) {
    return "飞行控制";
  }
  if (source.includes("target")) return "目标分配";
  if (source.includes("dispatch")) return "系统分发";
  if (source.includes("todo")) return "任务调度";
  if (source.includes("safety")) return "安全校验";
  if (source.includes("recycle") || source.includes("lifespan") || source.includes("clearres")) {
    return "维护动作";
  }
  return "未分类动作";
}

function deriveEntityType(
  platform: Record<string, unknown> | undefined,
  binding: RuntimeActionBinding | undefined,
  executorId: string,
): string {
  const raw = firstNonEmpty([
    stringValue(platform?.role),
    stringValue(platform?.type),
    stringValue(platform?.entityType),
  ]);
  if (raw) return raw;
  if (binding?.instanceId) return "runtime_platform";
  if (executorId.includes("executor") || executorId.includes("dispatcher")) return "system_executor";
  return "unknown_executor";
}

function entityTypeLabelFor(entityType: string, domainProfile?: string): string {
  const normalized = entityType.toLowerCase();
  if (domainProfile === "forest-fire") {
    if (normalized.includes("firefighting") || normalized.includes("aircraft") || normalized.includes("airtanker")) {
      return "灭火飞机";
    }
    if (normalized.includes("bomb")) return "灭火弹";
    if (normalized.includes("fire_source")) return "火情目标";
    if (normalized.includes("uav")) return "感知平台";
  }
  if (normalized.includes("system") || normalized.includes("executor")) return "系统执行器";
  if (normalized.includes("runtime")) return "运行时平台";
  if (normalized.includes("aircraft")) return "飞行平台";
  if (normalized.includes("uav")) return "无人平台";
  if (normalized.includes("target")) return "目标";
  return "未知执行器";
}

function sideLabelFrom(platform: Record<string, unknown> | undefined): string | undefined {
  return firstNonEmpty([
    stringValue(platform?.iffcode),
    stringValue(platform?.group),
    stringValue(platform?.side),
    stringValue(platform?.camp),
  ]);
}

function locationTextFrom(platform: Record<string, unknown> | undefined): string | undefined {
  if (!platform) return undefined;
  const location = objectRecord(platform.position) ??
    objectRecord(platform.location) ??
    objectRecord(platform.detectionLocation) ??
    objectRecord(platform.entityLocation) ??
    platform;
  const lon = numberValue(location.lon ?? location.lng ?? location.longitude);
  const lat = numberValue(location.lat ?? location.latitude);
  const hgt = numberValue(location.hgt ?? location.alt ?? location.height);
  if (lon === undefined && lat === undefined && hgt === undefined) return undefined;
  return `位置 ${formatNumber(lon, 4)}, ${formatNumber(lat, 4)} H=${formatNumber(hgt, 0)}`;
}

function isMaintenanceLike(actionKey: string): boolean {
  const normalized = actionKey.toLowerCase();
  return normalized.includes("recycle") ||
    normalized.includes("lifespan") ||
    normalized.includes("clearres");
}

function prettifyKey(key: string): string {
  const normalized = key.replace(/^runtime-action:/, "");
  const spaced = normalized
    .replace(/[:_;-]+/g, " ")
    .replace(/([a-z0-9])([A-Z])/g, "$1 $2")
    .trim();
  return spaced || "未知动作";
}

function firstNonEmpty(values: Array<string | undefined>): string | undefined {
  for (const value of values) {
    if (value && value.trim()) return value.trim();
  }
  return undefined;
}

function shortToken(value: string): string {
  const compact = value.replace(/[^a-zA-Z0-9]+/g, "");
  if (!compact) return "unknown";
  return compact.length > 6 ? compact.slice(-6) : compact;
}

function formatNumber(value: number | undefined, digits: number): string {
  return value === undefined ? "—" : value.toFixed(digits);
}

function numberValue(value: unknown): number | undefined {
  const number = Number(value);
  return Number.isFinite(number) ? number : undefined;
}

function stringValue(value: unknown): string {
  return typeof value === "string" ? value : "";
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? (value as Record<string, unknown>)
    : undefined;
}
