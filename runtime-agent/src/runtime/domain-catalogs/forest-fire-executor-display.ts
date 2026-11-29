export type ExecutorDisplayPriority = "normal" | "low";

export type ForestFireActionDisplay = {
  actionLabel: string;
  actionDescription?: string;
  capabilityCategory: string;
  groupLabel?: string;
  isUserFacing: boolean;
  priority: ExecutorDisplayPriority;
};

export type ForestFireEntityDisplay = {
  entityName: string;
  entityType: string;
  entityTypeLabel: string;
  groupLabel: string;
};

const ACTION_DISPLAY: Record<string, ForestFireActionDisplay> = {
  NewHeading: {
    actionLabel: "执行航点",
    actionDescription: "指令无人机飞往指定航点并保持火情观测",
    capabilityCategory: "无人机观测",
    groupLabel: "感知平台",
    isUserFacing: true,
    priority: "normal",
  },
  setAircraftSpeedHeadingHeight: {
    actionLabel: "调整飞行速度/航向/高度",
    actionDescription: "控制灭火飞机速度、航向和高度",
    capabilityCategory: "飞行控制",
    groupLabel: "灭火飞机",
    isUserFacing: true,
    priority: "normal",
  },
  releaseFireSuppressionBomb: {
    actionLabel: "投放灭火弹",
    actionDescription: "向指定火源投放灭火弹",
    capabilityCategory: "投弹灭火",
    groupLabel: "灭火飞机",
    isUserFacing: true,
    priority: "normal",
  },
  changeFireSuppressionTarget: {
    actionLabel: "调整灭火弹目标",
    actionDescription: "更新灭火弹制导目标",
    capabilityCategory: "目标制导",
    groupLabel: "灭火弹",
    isUserFacing: true,
    priority: "normal",
  },
  markFireSuppressionHit: {
    actionLabel: "灭火弹命中判定",
    actionDescription: "记录灭火弹命中火源后的反馈",
    capabilityCategory: "命中反馈",
    groupLabel: "灭火弹",
    isUserFacing: true,
    priority: "low",
  },
  selfDestroyFireSuppressionBomb: {
    actionLabel: "灭火弹自毁",
    actionDescription: "处置未命中或过期灭火弹",
    capabilityCategory: "安全处置",
    groupLabel: "灭火弹",
    isUserFacing: true,
    priority: "low",
  },
  LifeSpanInvalidStopStepClearRes: {
    actionLabel: "结束生命周期",
    actionDescription: "清理生命周期结束后的资源",
    capabilityCategory: "维护动作",
    groupLabel: "维护动作",
    isUserFacing: false,
    priority: "low",
  },
  Recycle: {
    actionLabel: "回收资源",
    actionDescription: "回收实例资源",
    capabilityCategory: "维护动作",
    groupLabel: "维护动作",
    isUserFacing: false,
    priority: "low",
  },
  "action-dispatcher": {
    actionLabel: "系统命令分发器",
    actionDescription: "将 runtime-agent 决策命令分发到 LaViC 控制面",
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

export function forestFireActionDisplay(
  actionKey: string | undefined,
): ForestFireActionDisplay | undefined {
  if (!actionKey) return undefined;
  return ACTION_DISPLAY[actionKey];
}

export function isForestFireMaintenanceAction(actionKey: string | undefined): boolean {
  const display = forestFireActionDisplay(actionKey);
  return Boolean(display && !display.isUserFacing);
}

export function forestFireEntityDisplay(input: {
  entityId?: string;
  label?: unknown;
  displayName?: unknown;
  agentName?: unknown;
  role?: unknown;
  executorId?: string;
}): ForestFireEntityDisplay | undefined {
  const entityId = String(input.entityId ?? input.executorId ?? "");
  const fields = [
    entityId,
    stringValue(input.label),
    stringValue(input.displayName),
    stringValue(input.agentName),
    stringValue(input.role),
  ].filter(Boolean);
  const signature = fields.join(" ").toLowerCase();
  const sequence = sequenceToken(fields) ?? shortToken(entityId);

  if (signature.includes("action-dispatcher")) {
    return {
      entityName: "系统命令分发器",
      entityType: "system_executor",
      entityTypeLabel: "系统执行器",
      groupLabel: "系统执行器",
    };
  }

  if (
    signature.includes("airtanker") ||
    signature.includes("firefighting_aircraft") ||
    signature.includes("运-5") ||
    signature.includes("y5")
  ) {
    return {
      entityName: sequence ? `运-5灭火机 ${sequence}` : "运-5灭火机",
      entityType: "firefighting_aircraft",
      entityTypeLabel: "灭火飞机",
      groupLabel: "灭火飞机",
    };
  }

  if (signature.includes("fire-bomb") || signature.includes("firesuppressionbomb") || signature.includes("灭火弹")) {
    return {
      entityName: sequence ? `灭火弹 ${sequence}` : "灭火弹",
      entityType: "fire_suppression_bomb",
      entityTypeLabel: "灭火弹",
      groupLabel: "灭火弹",
    };
  }

  if (signature.includes("fire-source") || signature.includes("fire_source") || signature.includes("火源")) {
    return {
      entityName: sequence ? `火源 ${sequence}` : "火源",
      entityType: "fire_source",
      entityTypeLabel: "火情目标",
      groupLabel: "火情目标",
    };
  }

  if (signature.includes("uav-observer") || signature.includes("uav") || signature.includes("无人机")) {
    return {
      entityName: sequence ? `巡查无人机 ${sequence}` : "巡查无人机",
      entityType: "uav_observer",
      entityTypeLabel: "感知平台",
      groupLabel: "感知平台",
    };
  }

  return undefined;
}

function sequenceToken(values: string[]): string | undefined {
  for (const value of values) {
    const chineseNumber = value.match(/(?:运-5灭火(?:飞机|机)|灭火弹|火源|无人机|巡查无人机)\s*([0-9]{1,5})/u);
    if (chineseNumber) return chineseNumber[1].padStart(chineseNumber[1].length <= 2 ? 2 : 1, "0");
    const trailingNumber = value.match(/(?:^|[-_\s;])([0-9]{1,5})(?:$|[^0-9])/u);
    if (trailingNumber) return trailingNumber[1].padStart(trailingNumber[1].length <= 2 ? 2 : 1, "0");
  }
  return undefined;
}

function shortToken(value: string): string | undefined {
  if (!value) return undefined;
  const compact = value.replace(/[^a-zA-Z0-9]+/g, "");
  if (!compact) return undefined;
  return compact.length > 6 ? compact.slice(-6) : compact;
}

function stringValue(value: unknown): string {
  return typeof value === "string" ? value : "";
}
