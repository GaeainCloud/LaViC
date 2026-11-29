import JSON5 from "json5";

import type {
  ControlPlaneCommand,
  PrimitiveAction,
  Proposal,
  ReviewDecision,
} from "../schemas/runtime.js";
import { configuredAgentValue } from "../runtime/domain-config.js";

import type { ProposalTask, ReviewTask } from "./types.js";
import {
  constrainDomainRejectedCommandActions,
  domainRejectedCommandActions,
  filterDomainRejectedCommandActions,
} from "./domain-policy.js";
import {
  constrainDomainProposal,
  shouldAlignDomainReviewCommands,
} from "./domain-adapters/index.js";
import {
  stableId,
  summarizeLocation,
} from "./shared.js";

export function inferArtifactType(task: ProposalTask, rawType?: string): string {
  if (rawType && !["action", "command", "proposal"].includes(rawType)) {
    return rawType;
  }
  const configured = configuredAgentValue({
    scenario: task.scenario,
    agent: task.agent,
    section: "llm",
    key: "defaultArtifactTypes",
    valueKey: "type",
  });
  if (configured) return configured;
  return "artifact";
}

export function normalizePrimitiveActions(
  rawActions: unknown,
  task: ProposalTask,
): PrimitiveAction[] {
  if (!Array.isArray(rawActions)) {
    return [];
  }

  const validTypes = new Set([
    "POINT_FLY",
    "SET_ROUTE",
    "SET_SPEED",
    "SET_TARGET",
    "SET_HANDLE_AGENTS",
    "FIRE",
    "DETONATE",
    "PAUSE",
    "RESUME",
    "STOP",
  ]);

  return rawActions.flatMap((entry, index) => {
    if (!entry || typeof entry !== "object") {
      return [];
    }
    const action = entry as Record<string, unknown>;
    const requestedType =
      typeof action.type === "string"
        ? action.type
        : typeof action.actionType === "string"
          ? action.actionType
          : "";
    const normalizedType = requestedType.toUpperCase();
    if (!validTypes.has(normalizedType)) {
      return [];
    }

    const agentId =
      typeof action.agentId === "string"
        ? action.agentId
        : typeof action.aircraftId === "string"
          ? action.aircraftId
          : typeof action.agent_id === "string"
            ? action.agent_id
            : task.agent.agentId;

    return [
      {
        commandId:
          typeof action.commandId === "string"
            ? action.commandId
            : `act_${stableId([task.agent.agentId, task.tickId, index, normalizedType])}`,
        type: normalizedType as PrimitiveAction["type"],
        agentId,
        targetId:
          typeof action.targetId === "string"
            ? action.targetId
            : typeof action.fireSourceId === "string"
              ? action.fireSourceId
              : undefined,
        params:
          action.params && typeof action.params === "object"
            ? (action.params as PrimitiveAction["params"])
            : {},
        idempotencyKey:
          typeof action.idempotencyKey === "string"
            ? action.idempotencyKey
            : `${task.scenario.recordSig}:${task.tickId}:${task.agent.agentId}:${index}`,
      },
    ];
  });
}

export function normalizeArtifacts(
  rawArtifacts: unknown,
  rawActions: unknown,
  rawType: string | undefined,
  task: ProposalTask,
): Proposal["artifacts"] {
  const inferredType = inferArtifactType(task, rawType);
  const artifacts = Array.isArray(rawArtifacts)
    ? rawArtifacts
        .filter(
          (artifact): artifact is Record<string, unknown> =>
            !!artifact && typeof artifact === "object",
        )
        .map((artifact) => ({
          type:
            typeof artifact.type === "string"
              ? artifact.type
              : inferredType,
          ...artifact,
        }))
    : [];
  if (artifacts.length > 0) {
    return artifacts;
  }

  return Array.isArray(rawActions)
    ? rawActions
        .filter(
          (artifact): artifact is Record<string, unknown> =>
            !!artifact && typeof artifact === "object",
        )
        .map((artifact) => ({
          type: inferredType,
          ...artifact,
        }))
    : [];
}

export function normalizeWorldEntityActionName(actionName: string): string {
  const trimmed = actionName.trim();
  const aliases: Record<string, string> = {
    SetHeading: "Heading",
    SetHeight: "Height",
    SetSpeed: "Speed",
    setHeading: "Heading",
    setHeight: "Height",
    setSpeed: "Speed",
    setFlightCtrl: "flying",
    setFlightControl: "flying",
    SetFlightCtrl: "flying",
    SetFlightControl: "flying",
    flight_control: "flying",
    flightControl: "flying",
    KeepRoute: "flying",
    keepRoute: "flying",
    keep_route: "flying",
    MaintainRoute: "flying",
    maintainRoute: "flying",
  };
  return aliases[trimmed] ?? trimmed;
}

export function isFlightAction(actionName: unknown): actionName is "Heading" | "Height" | "Speed" {
  return (
    typeof actionName === "string" &&
    ["Heading", "Height", "Speed"].includes(normalizeWorldEntityActionName(actionName))
  );
}

export function isFlightLikeAction(actionName: unknown): boolean {
  return (
    typeof actionName === "string" &&
    ["Heading", "Height", "Speed", "flying"].includes(
      normalizeWorldEntityActionName(actionName),
    )
  );
}

export function toFiniteNumber(value: unknown): number | undefined {
  if (typeof value === "number" && Number.isFinite(value)) {
    return value;
  }
  if (typeof value === "string" && value.trim().length > 0) {
    const parsed = Number(value.trim());
    if (Number.isFinite(parsed)) {
      return parsed;
    }
  }
  return undefined;
}

export function extractFlightProfile(
  ...sources: Array<Record<string, unknown> | undefined>
): Record<string, number> {
  const profile: Record<string, number> = {};
  for (const [sourceKey, targetKey] of [
    ["Heading", "heading"],
    ["Height", "height"],
    ["Speed", "speed"],
  ] as const) {
    for (const source of sources) {
      if (!source) {
        continue;
      }
      const value =
        toFiniteNumber(source[sourceKey]) ??
        toFiniteNumber(source[targetKey]);
      if (value !== undefined) {
        profile[targetKey] = value;
        break;
      }
    }
  }
  return profile;
}

export function parseLooseWorldEntityCommand(entry: unknown): Record<string, unknown> | null {
  if (typeof entry !== "string") {
    return null;
  }
  const trimmed = entry.trim();
  if (trimmed.startsWith("{") && trimmed.endsWith("}")) {
    try {
      const parsed = JSON5.parse(trimmed);
      if (
        parsed &&
        typeof parsed === "object" &&
        !Array.isArray(parsed)
      ) {
        return parsed as Record<string, unknown>;
      }
    } catch {
      // Fall through to looser command parsers.
    }
  }
  if (!trimmed.startsWith("world.entity.command.action")) {
    return null;
  }

  const colonIndex = trimmed.indexOf(":{");
  if (colonIndex >= 0) {
    const payloadText = trimmed.slice(colonIndex + 1);
    try {
      const parsed = JSON5.parse(payloadText);
      if (parsed && typeof parsed === "object") {
        return {
          name: "world.entity.command.action",
          payload: parsed,
        };
      }
    } catch {
      return null;
    }
  }

  const assignmentPrefix = "world.entity.command.action:";
  const parseDelimitedAssignment = (
    remainder: string,
    separator: "," | "|",
  ): Record<string, unknown> | null => {
    const segments: string[] = [];
    let current = "";
    let braceDepth = 0;
    let bracketDepth = 0;
    let inString = false;
    let escaped = false;
    for (const char of remainder) {
      if (inString) {
        current += char;
        if (escaped) {
          escaped = false;
          continue;
        }
        if (char === "\\") {
          escaped = true;
          continue;
        }
        if (char === "\"") {
          inString = false;
        }
        continue;
      }
      if (char === "\"") {
        inString = true;
        current += char;
        continue;
      }
      if (char === "{") {
        braceDepth += 1;
      } else if (char === "}") {
        braceDepth = Math.max(0, braceDepth - 1);
      } else if (char === "[") {
        bracketDepth += 1;
      } else if (char === "]") {
        bracketDepth = Math.max(0, bracketDepth - 1);
      }
      if (char === separator && braceDepth === 0 && bracketDepth === 0) {
        if (current.trim().length > 0) {
          segments.push(current.trim());
        }
        current = "";
        continue;
      }
      current += char;
    }
    if (current.trim().length > 0) {
      segments.push(current.trim());
    }

    const payload: Record<string, unknown> = {};
    for (const segment of segments) {
      const equalsIndex = segment.indexOf("=");
      if (equalsIndex < 0) {
        continue;
      }
      const key = segment.slice(0, equalsIndex).trim();
      const rawValue = segment.slice(equalsIndex + 1).trim();
      if (!key || rawValue.length === 0) {
        continue;
      }
      if (key === "params") {
        try {
          const parsed = JSON5.parse(rawValue);
          if (parsed && typeof parsed === "object") {
            payload.params = parsed;
            continue;
          }
        } catch {
          payload.params = {
            value: rawValue,
          };
          continue;
        }
      }
      payload[key] = rawValue.replace(/^"(.*)"$/s, "$1");
    }

    if (Object.keys(payload).length > 0) {
      return {
        name: "world.entity.command.action",
        payload,
      };
    }
    return null;
  };

  if (trimmed.startsWith(assignmentPrefix)) {
    const remainder = trimmed.slice(assignmentPrefix.length).trim();
    const parsed = parseDelimitedAssignment(remainder, ",");
    if (parsed) {
      return parsed;
    }
  }

  const pipePrefix = "world.entity.command.action|";
  if (trimmed.startsWith(pipePrefix)) {
    const remainder = trimmed.slice(pipePrefix.length).trim();
    const parsed = parseDelimitedAssignment(remainder, "|");
    if (parsed) {
      return parsed;
    }
  }

  const parenMatch = trimmed.match(
    /^world\.entity\.command\.action\((.*)\)$/s,
  );
  if (!parenMatch) {
    return null;
  }

  const inner = parenMatch[1] ?? "";
  const entityId = inner.match(/(?:target|entityId|agent_id|agentId)=([^,)\s]+)/)?.[1];
  const action = inner.match(/action=([^,)\s]+)/)?.[1];
  const paramsText = inner.match(/params=([^)]*)$/)?.[1];
  const params: Record<string, unknown> = {};
  if (paramsText) {
    for (const segment of paramsText.split("&")) {
      const [rawKey, rawValue] = segment.split("=");
      const key = rawKey?.trim();
      const value = rawValue?.trim();
      if (!key || !value) {
        continue;
      }
      if (key === "Location") {
        const [lon, lat, hgt] = value.split(",").map((item) => Number(item));
        params.Location = {
          lon,
          lat,
          hgt,
        };
        continue;
      }
      params[key] = value;
    }
  }

  return {
    name: "world.entity.command.action",
    payload: {
      entityId,
      action,
      params,
    },
  };
}

export function expandFlyingCommand(
  payload: ControlPlaneCommand["payload"],
): Array<Pick<ControlPlaneCommand, "payload">> {
  if (!payload || typeof payload !== "object") {
    return [];
  }
  const objectPayload = payload as Record<string, unknown>;
  if (objectPayload.action !== "flying") {
    return [];
  }
  const params =
    objectPayload.params && typeof objectPayload.params === "object"
      ? (objectPayload.params as Record<string, unknown>)
      : {};
  const agentId =
    typeof objectPayload.agent_id === "string" ? objectPayload.agent_id : undefined;
  if (!agentId) {
    return [];
  }

  const expanded: Array<Pick<ControlPlaneCommand, "payload">> = [];
  for (const [sourceKey, action, targetKey] of [
    ["Heading", "Heading", "heading"],
    ["Height", "Height", "height"],
    ["Speed", "Speed", "speed"],
  ] as const) {
    const value = params[sourceKey];
    if (typeof value === "number" && Number.isFinite(value)) {
      expanded.push({
        payload: {
          agent_id: agentId,
          action,
          params: {
            [targetKey]: value,
          },
        },
      });
    }
  }
  return expanded;
}

export function normalizeCommands(
  rawCommands: unknown,
  rawActions: unknown,
  task: ProposalTask,
): ControlPlaneCommand[] {
  const commands: ControlPlaneCommand[] = [];
  const seenSignatures = new Set<string>();
  const commandEntries = Array.isArray(rawCommands)
    ? rawCommands
    : rawCommands && typeof rawCommands === "object"
      ? [rawCommands]
      : [];
  const getCommandSignature = (
    command: Pick<ControlPlaneCommand, "name" | "payload">,
  ) => {
    const payload =
      command.payload && typeof command.payload === "object"
        ? (command.payload as Record<string, unknown>)
        : {};
    const params =
      payload.params && typeof payload.params === "object"
        ? (payload.params as Record<string, unknown>)
        : {};
    const location = summarizeLocation(params.Location ?? params.location);
    return JSON.stringify({
      name: command.name,
      agent_id: payload.agent_id,
      action: payload.action,
      targetId: params.targetId ?? params.target,
      heading: params.heading,
      height: params.height,
      speed: params.speed,
      LaunchWpk: params.LaunchWpk,
      Location: location,
    });
  };
  const pushCommand = (command: ControlPlaneCommand) => {
    const signature = getCommandSignature(command);
    if (seenSignatures.has(signature)) {
      return;
    }
    seenSignatures.add(signature);
    commands.push(command);
  };
  const coerceFlightPayload = (
    payload: ControlPlaneCommand["payload"],
  ): ControlPlaneCommand["payload"] => {
    if (!payload || typeof payload !== "object") {
      return payload;
    }
    const objectPayload = payload as Record<string, unknown>;
    const params =
      objectPayload.params && typeof objectPayload.params === "object"
        ? (objectPayload.params as Record<string, unknown>)
        : {};
    const normalizedAction =
      typeof objectPayload.action === "string"
        ? normalizeWorldEntityActionName(objectPayload.action)
        : undefined;
    const profile = extractFlightProfile(objectPayload, params);
    const commandType = [params.commandType, params.CommandType, params.ControlScheme]
      .find((value) => typeof value === "string");
    const looksLikeFlight =
      normalizedAction === "flying" ||
      Boolean(
        typeof normalizedAction === "string" &&
          ["Heading", "Height", "Speed", "flying"].includes(normalizedAction),
      ) ||
      Object.keys(profile).length >= 2 ||
      (typeof commandType === "string" &&
        /(flight|route|simple)/i.test(commandType));
    if (!looksLikeFlight || typeof objectPayload.agent_id !== "string") {
      return payload;
    }
    return {
      agent_id: objectPayload.agent_id,
      action: "flying",
      params: {
        Heading: profile.heading,
        Height: profile.height,
        Speed: profile.speed,
      },
    };
  };
  const buildWorldEntityActionPayload = (
    command: Record<string, unknown>,
  ): ControlPlaneCommand["payload"] => {
    const params = command.params && typeof command.params === "object"
      ? ({ ...(command.params as Record<string, unknown>) })
      : {};
    const worldEntity =
      command.worldEntity && typeof command.worldEntity === "object"
        ? (command.worldEntity as Record<string, unknown>)
        : {};
    const nestedWorldCommand =
      worldEntity.command && typeof worldEntity.command === "object"
        ? (worldEntity.command as Record<string, unknown>)
        : {};
    const nestedCommand =
      command.command && typeof command.command === "object"
        ? (command.command as Record<string, unknown>)
        : {};
    const envelope =
      command.envelope && typeof command.envelope === "object"
        ? (command.envelope as Record<string, unknown>)
        : {};
    const inlineActionMatch =
      typeof command.action === "string"
        ? command.action.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+)$/)
        : typeof params.action === "string"
          ? params.action.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+)$/)
          : typeof envelope.action === "string"
            ? envelope.action.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+)$/)
            : null;
    const agentId =
      params.agent_id ??
      params.agentId ??
      command.agent_id ??
      envelope.agent_id ??
      envelope.agentId ??
      (command.entity === "world.entity.command.action" ? command.target : undefined) ??
      command.entity ??
      command.entityId ??
      command.target ??
      command.agentId ??
      nestedWorldCommand.agent_id ??
      nestedWorldCommand.agentId ??
      nestedCommand.agent_id ??
      nestedCommand.entity ??
      nestedCommand.agentId;
    const rawExplicitActionName =
      params.action ??
      params.Action ??
      envelope.action ??
      nestedWorldCommand.action ??
      nestedCommand.action ??
      (inlineActionMatch ? normalizeWorldEntityActionName(inlineActionMatch[1]) : undefined) ??
      (typeof command.action === "string"
        ? normalizeWorldEntityActionName(command.action)
        : undefined);
    const explicitActionInlineMatch =
      typeof rawExplicitActionName === "string"
        ? rawExplicitActionName.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+)$/)
        : null;
    const explicitActionName =
      explicitActionInlineMatch
        ? normalizeWorldEntityActionName(explicitActionInlineMatch[1])
        : rawExplicitActionName;
    const nestedParams =
      nestedCommand.params && typeof nestedCommand.params === "object"
        ? ({ ...(nestedCommand.params as Record<string, unknown>) })
        : {};
    const nestedWorldParams =
      nestedWorldCommand.params && typeof nestedWorldCommand.params === "object"
        ? ({ ...(nestedWorldCommand.params as Record<string, unknown>) })
        : {};
    const envelopeParams =
      envelope.params && typeof envelope.params === "object"
        ? ({ ...(envelope.params as Record<string, unknown>) })
        : {};
    const extraParams = { ...nestedWorldParams, ...nestedParams, ...envelopeParams };
    for (const [key, value] of Object.entries(params)) {
      if (!["agent_id", "agentId", "action"].includes(key)) {
        extraParams[key] = value;
      }
    }
    for (const [key, value] of Object.entries(command)) {
      if (
        ![
          "name",
          "payload",
          "params",
          "command",
          "envelope",
          "worldEntity",
          "agent_id",
          "agentId",
          "action",
          "actor",
          "commandId",
          "execution",
          "idempotencyKey",
          "version",
          "type",
        ].includes(key)
      ) {
        extraParams[key] = value;
      }
    }
    for (const [key, value] of Object.entries(nestedWorldCommand)) {
      if (!["agent_id", "agentId", "action", "params"].includes(key)) {
        extraParams[key] = value;
      }
    }
    const scalarValue =
      params.value ??
      params.Value ??
      nestedWorldParams.value ??
      nestedWorldCommand.value ??
      nestedParams.value ??
      envelopeParams.value ??
      command.value ??
      nestedCommand.value ??
      explicitActionInlineMatch?.[2] ??
      inlineActionMatch?.[2];
    const commandType =
      params.CommandType ??
      params.commandType ??
      nestedWorldParams.CommandType ??
      nestedWorldParams.commandType ??
      nestedParams.CommandType ??
      nestedParams.commandType ??
      envelopeParams.CommandType ??
      envelopeParams.commandType;
    const hasFlightProfile =
      Object.keys(
        extractFlightProfile(
          command,
          params,
          nestedWorldParams,
          nestedWorldCommand,
          nestedParams,
          envelopeParams,
        ),
      ).length >= 2;
    const inferredActionName = explicitActionName ?? (hasFlightProfile ? "flying" : undefined);
    const isConfiguredRejectedAction =
      typeof inferredActionName === "string" &&
      domainRejectedCommandActions(task.scenario).has(inferredActionName);
    const normalizedActionName =
      ((inferredActionName === "world.entity.command.action" ||
        isConfiguredRejectedAction ||
        inferredActionName === "DISPATCH_PLATFORM") &&
        ((typeof commandType === "string" &&
          /(flight|route|simple)/i.test(commandType)) ||
          hasFlightProfile)) ||
      inferredActionName === "flying"
        ? "flying"
        : inferredActionName;
    if (scalarValue !== undefined) {
      if (normalizedActionName === "Heading" && extraParams.heading === undefined) {
        extraParams.heading = scalarValue;
      }
      if (normalizedActionName === "Height" && extraParams.height === undefined) {
        extraParams.height = scalarValue;
      }
      if (normalizedActionName === "Speed" && extraParams.speed === undefined) {
        extraParams.speed = scalarValue;
      }
    }
    if (
      nestedCommand.value !== undefined &&
      typeof normalizedActionName === "string" &&
      !Object.keys(extraParams).includes(normalizedActionName.toLowerCase())
    ) {
      extraParams[normalizedActionName.toLowerCase()] = nestedCommand.value;
    }
    const targetId =
      params.targetId ??
      params.TargetId ??
      params.target ??
      params.Target ??
      nestedWorldParams.targetId ??
      nestedWorldParams.TargetId ??
      nestedWorldParams.target ??
      nestedWorldParams.Target ??
      envelopeParams.targetId ??
      envelopeParams.TargetId ??
      envelopeParams.target ??
      envelopeParams.Target ??
      command.target ??
      command.fireSourceId ??
      nestedCommand.targetId ??
      nestedParams.targetId ??
      nestedParams.target;
    if (targetId !== undefined && !Object.keys(extraParams).includes("targetId")) {
      extraParams.targetId = targetId;
    }

    const location = summarizeLocation(
      params.Location ??
      params.location ??
      nestedWorldParams.Location ??
      nestedWorldParams.location ??
      envelopeParams.Location ??
      envelopeParams.location ??
      nestedParams.Location ??
      nestedParams.location,
    );
    if (location) {
      extraParams.Location = location;
    }

    return {
      agent_id: agentId,
      action: normalizedActionName,
      params: {
        ...extraParams,
      },
    };
  };

  if (commandEntries.length > 0) {
    for (const [index, entry] of commandEntries.entries()) {
      const parsedStringCommand = parseLooseWorldEntityCommand(entry);
      const wrappedWorldEntityCommand =
        !parsedStringCommand &&
        entry &&
        typeof entry === "object" &&
        !Array.isArray(entry) &&
        "world.entity.command.action" in (entry as Record<string, unknown>) &&
        (entry as Record<string, unknown>)["world.entity.command.action"] &&
        typeof (entry as Record<string, unknown>)["world.entity.command.action"] === "object"
          ? {
              name: "world.entity.command.action",
              payload: (entry as Record<string, unknown>)[
                "world.entity.command.action"
              ] as Record<string, unknown>,
            }
          : null;
      const nestedWorldEntityCommand =
        !parsedStringCommand &&
        !wrappedWorldEntityCommand &&
        entry &&
        typeof entry === "object" &&
        !Array.isArray(entry) &&
        "worldEntity" in (entry as Record<string, unknown>) &&
        (entry as Record<string, unknown>).worldEntity &&
        typeof (entry as Record<string, unknown>).worldEntity === "object" &&
        ((entry as Record<string, unknown>).worldEntity as Record<string, unknown>)
          .command &&
        typeof ((entry as Record<string, unknown>).worldEntity as Record<string, unknown>)
          .command === "object"
          ? {
              name: "world.entity.command.action",
              payload:
                ((entry as Record<string, unknown>).worldEntity as Record<string, unknown>)
                  .command as Record<string, unknown>,
            }
          : null;
      const command = (
        parsedStringCommand ??
        wrappedWorldEntityCommand ??
        nestedWorldEntityCommand ??
        (entry && typeof entry === "object"
          ? (entry as Record<string, unknown>)
          : undefined)
      ) as Record<string, unknown> | undefined;
      if (!command) {
        continue;
      }
      const commandAction =
        typeof command.action === "string" ? command.action : undefined;
      const name =
        typeof command.name === "string"
          ? command.name
          : typeof command.type === "string" &&
              command.type === "world.entity.command.action"
            ? "world.entity.command.action"
          : typeof command.commandName === "string"
            ? command.commandName
          : typeof command.command === "string"
            ? command.command
            : command.actionType === "world.entity.command.action"
              ? "world.entity.command.action"
            : commandAction === "world.entity.command.action"
              ? "world.entity.command.action"
            : typeof command.entityId === "string" ||
                typeof command.entity === "string" ||
                typeof command.agentId === "string"
              ? "world.entity.command.action"
            : undefined;
      if (!name) {
        continue;
      }

      const payload = (() => {
        if (name === "world.entity.command.action") {
          return coerceFlightPayload(buildWorldEntityActionPayload(
            command.payload && typeof command.payload === "object"
              ? {
                  ...command,
                  ...(command.payload as Record<string, unknown>),
                }
              : command,
          ));
        }
        if (command.payload && typeof command.payload === "object") {
          return command.payload as ControlPlaneCommand["payload"];
        }
        return {};
      })();

      const expandedFlyingPayloads =
        name === "world.entity.command.action"
          ? expandFlyingCommand(payload)
          : [];
      const payloadVariants =
        expandedFlyingPayloads.length > 0
          ? expandedFlyingPayloads.map((item) => item.payload)
          : [payload];

      for (const [variantIndex, payloadVariant] of payloadVariants.entries()) {
        pushCommand({
        commandId:
          typeof command.commandId === "string"
            ? command.commandId
            : `cmd_${stableId([task.agent.agentId, task.tickId, index, variantIndex, name])}`,
        actor: {
          actorId: task.agent.agentId,
          actorType: "agent",
          roles: [task.agent.role],
          scopes: task.agent.requiredScopes,
          sourceAdapter: "runtime-agent",
        },
        name: name as ControlPlaneCommand["name"],
        version: "v1",
        execution: {
          dryRun: false,
          idempotencyKey:
            typeof command.idempotencyKey === "string"
              ? command.idempotencyKey
              : `${task.scenario.recordSig}:${task.tickId}:${task.agent.agentId}:${index}:${variantIndex}`,
          priority: "high",
        },
        payload: payloadVariant,
      });
      }
    }
  }

  if (
    task.agent.allowedCommands.includes("world.entity.command.action") &&
    Array.isArray(rawActions)
  ) {
    for (const [index, entry] of rawActions.entries()) {
      if (!entry || typeof entry !== "object") {
        continue;
      }
      const intent = entry as Record<string, unknown>;
      const explicitWorldAction =
        intent.actionType === "world.entity.command.action" ||
        (intent.command && typeof intent.command === "object");
      const agentId =
        typeof intent.agentId === "string"
          ? intent.agentId
          : typeof intent.aircraftId === "string"
            ? intent.aircraftId
            : typeof intent.agent_id === "string"
              ? intent.agent_id
              : typeof intent.entityId === "string"
                ? intent.entityId
                : typeof intent.entity === "string"
                  ? intent.entity
                : undefined;
      if (!agentId) {
        continue;
      }

      if (explicitWorldAction) {
        const payload = buildWorldEntityActionPayload(intent);
        pushCommand({
          commandId: `cmd_${stableId([task.agent.agentId, task.tickId, "intent", index])}`,
          actor: {
            actorId: task.agent.agentId,
            actorType: "agent",
            roles: [task.agent.role],
            scopes: task.agent.requiredScopes,
            sourceAdapter: "runtime-agent",
          },
          name: "world.entity.command.action",
          version: "v1",
          execution: {
            dryRun: false,
            idempotencyKey: `${task.scenario.recordSig}:${task.tickId}:${task.agent.agentId}:intent:${index}`,
            priority: "high",
          },
          payload: {
            ...(payload as Record<string, unknown>),
            params: {
              source: "runtime-agent-llm",
              ...((payload as { params?: Record<string, unknown> }).params ?? {}),
            },
          } as ControlPlaneCommand["payload"],
        });
        continue;
      }

      const targetId =
        typeof intent.targetId === "string"
          ? intent.targetId
          : typeof intent.fireSourceId === "string"
            ? intent.fireSourceId
            : undefined;
      const actionName =
        typeof intent.action === "string"
          ? normalizeWorldEntityActionName(intent.action)
          : typeof intent.actionType === "string"
            ? normalizeWorldEntityActionName(intent.actionType)
            : undefined;
      if (!actionName) {
        continue;
      }

      if (commands.length > 0 && isFlightLikeAction(actionName)) {
        const existingFlight = commands.some((command) => {
          const payload =
            command.payload && typeof command.payload === "object"
              ? (command.payload as Record<string, unknown>)
              : {};
          return (
            payload.agent_id === agentId &&
            isFlightLikeAction(payload.action)
          );
        });
        if (existingFlight) {
          continue;
        }
      }

      pushCommand({
        commandId: `cmd_${stableId([task.agent.agentId, task.tickId, "intent", index])}`,
        actor: {
          actorId: task.agent.agentId,
          actorType: "agent",
          roles: [task.agent.role],
          scopes: task.agent.requiredScopes,
          sourceAdapter: "runtime-agent",
        },
        name: "world.entity.command.action",
        version: "v1",
        execution: {
          dryRun: false,
          idempotencyKey: `${task.scenario.recordSig}:${task.tickId}:${task.agent.agentId}:intent:${index}`,
          priority: "high",
        },
        payload: {
          agent_id: agentId,
          action: actionName,
          params: {
            ...(targetId ? { targetId } : {}),
            source: "runtime-agent-llm",
            ...((intent.params && typeof intent.params === "object")
              ? (intent.params as Record<string, unknown>)
              : {}),
          },
        },
      });
    }
  }

  return commands;
}

export function normalizeProposal(
  raw: Record<string, unknown>,
  task: ProposalTask,
): Proposal {
  const rawType = typeof raw.type === "string" ? raw.type : undefined;
  const actions = normalizePrimitiveActions(raw.actions, task);
  const commands = normalizeCommands(raw.commands, raw.actions, task);
  const artifacts = normalizeArtifacts(raw.artifacts, raw.actions, rawType, task);
  const consumes = Array.isArray(raw.consumes)
    ? raw.consumes.filter((value): value is string => typeof value === "string")
    : ["snapshot"];
  const requestedType = rawType ?? "";
  const normalizedType =
    requestedType === "action" || requestedType === "command"
      ? requestedType
      : actions.length > 0
        ? "action"
        : "command";

  const normalized: Proposal = {
    proposalId:
      typeof raw.proposalId === "string" && raw.proposalId.length > 0
        ? raw.proposalId
        : `proposal_${stableId([task.agent.agentId, task.tickId, "normalized"])}`,
    agentId:
      typeof raw.agentId === "string" && raw.agentId.length > 0
        ? raw.agentId
        : task.agent.agentId,
    tickId:
      typeof raw.tickId === "number" && Number.isFinite(raw.tickId)
        ? raw.tickId
        : task.tickId,
    type: normalizedType,
    confidence:
      typeof raw.confidence === "number" && Number.isFinite(raw.confidence)
        ? Math.max(0, Math.min(1, raw.confidence))
        : 0.7,
    rationale:
      typeof raw.rationale === "string" && raw.rationale.length > 0
        ? raw.rationale
        : "LLM returned a normalized proposal.",
    actions,
    commands,
    artifacts,
    consumes,
  };

  const domainConstrained = constrainDomainProposal(normalized, task);
  if (domainConstrained) {
    return domainConstrained;
  }
  return constrainDomainRejectedCommandActions(normalized, task.scenario);
}

export function normalizeReview(
  raw: Record<string, unknown>,
  task: ReviewTask,
): ReviewDecision {
  const rawApprovedActions = Array.isArray(raw.approvedActions)
    ? raw.approvedActions
    : [];
  const rawApprovedCommands = Array.isArray(raw.approvedCommands)
    ? raw.approvedCommands
    : [];
  const approvedActions = normalizePrimitiveActions(
    rawApprovedActions,
    {
      ...task,
      kind: "proposal",
      previousTicks: [],
      upstreamProposals: [],
    },
  );
  const approvedCommands = normalizeCommands(
    rawApprovedCommands,
    rawApprovedActions,
    {
      ...task,
      kind: "proposal",
      previousTicks: [],
      upstreamProposals: [],
    },
  );
  const notes = Array.isArray(raw.notes)
    ? raw.notes.filter((value): value is string => typeof value === "string")
    : ["LLM returned a normalized review decision."];
  const fallbackApproved =
    (rawApprovedActions.length > 0 && approvedActions.length === 0) ||
    (rawApprovedCommands.length > 0 && approvedCommands.length === 0) ||
    notes.some((note) => /approve|approved|批准|通过/i.test(note));
  const proposalActions = task.proposals.flatMap((proposal) => proposal.actions);
  const proposalCommands = task.proposals.flatMap((proposal) => proposal.commands);
  const rejectedActions = Array.isArray(raw.rejectedActions)
    ? raw.rejectedActions.flatMap((entry) => {
        if (entry && typeof entry === "object") {
          const rejected = entry as Record<string, unknown>;
          const commandId =
            typeof rejected.commandId === "string"
              ? rejected.commandId
              : typeof rejected.proposalId === "string"
                ? rejected.proposalId
                : undefined;
          const reason =
            typeof rejected.reason === "string"
              ? rejected.reason
              : "LLM reviewer rejected this proposal or command.";
          const agentId =
            typeof rejected.agentId === "string"
              ? rejected.agentId
              : task.agent.agentId;
          return commandId ? [{ commandId, reason, agentId }] : [];
        }
        if (typeof entry === "string" && entry.length > 0) {
          return [
            {
              commandId: entry,
              reason: "LLM reviewer rejected this proposal or command.",
              agentId: task.agent.agentId,
            },
          ];
        }
        return [];
      })
    : [];
  const constrainStrikeReview =
    shouldAlignDomainReviewCommands(task) && proposalCommands.length > 0;
  const alignedApprovedCommands = constrainStrikeReview
    ? alignApprovedCommandsToProposals(approvedCommands, proposalCommands)
    : approvedCommands;

  const normalized = {
    tickId:
      typeof raw.tickId === "number" && Number.isFinite(raw.tickId)
        ? raw.tickId
        : task.tickId,
    approvedActions:
      constrainStrikeReview
        ? fallbackApproved
          ? proposalActions
          : []
        : approvedActions.length > 0
        ? approvedActions
        : fallbackApproved
          ? proposalActions
          : [],
    approvedCommands: (() => {
      const approved =
        alignedApprovedCommands.length > 0
          ? alignedApprovedCommands
          : fallbackApproved
            ? proposalCommands
            : [];
      const rejectedCommandIds = new Set(
        rejectedActions.map((entry) => entry.commandId),
      );
      return approved.filter((command) => !rejectedCommandIds.has(command.commandId));
    })(),
    rejectedActions,
    notes,
  };

  return filterDomainRejectedCommandActions(normalized, task.scenario);
}

export function commandDedupKey(command: ControlPlaneCommand): string {
  const payload =
    command.payload && typeof command.payload === "object"
      ? (command.payload as Record<string, unknown>)
      : {};
  const params =
    payload.params && typeof payload.params === "object"
      ? (payload.params as Record<string, unknown>)
      : {};

  return [
    command.name,
    typeof payload.agent_id === "string" ? payload.agent_id : "",
    typeof payload.action === "string" ? payload.action : "",
    typeof params.targetId === "string" ? params.targetId : "",
    JSON.stringify(
      Object.fromEntries(
        Object.entries(params)
          .filter(([key]) => key !== "source")
          .sort(([left], [right]) => left.localeCompare(right)),
      ),
    ),
  ].join("|");
}

export function commandActionTargetKey(command: ControlPlaneCommand): string | undefined {
  if (command.name !== "world.entity.command.action") {
    return undefined;
  }
  const payload =
    command.payload && typeof command.payload === "object"
      ? (command.payload as Record<string, unknown>)
      : {};
  const params =
    payload.params && typeof payload.params === "object"
      ? (payload.params as Record<string, unknown>)
      : {};
  const action = typeof payload.action === "string" ? payload.action : undefined;
  const targetId =
    typeof params.targetId === "string"
      ? params.targetId
      : typeof payload.targetId === "string"
        ? payload.targetId
        : undefined;
  return action && targetId ? `${action}|${targetId}` : undefined;
}

function commandActorActionTargetKey(command: ControlPlaneCommand): string | undefined {
  if (command.name !== "world.entity.command.action") {
    return undefined;
  }
  const payload =
    command.payload && typeof command.payload === "object"
      ? (command.payload as Record<string, unknown>)
      : {};
  const params =
    payload.params && typeof payload.params === "object"
      ? (payload.params as Record<string, unknown>)
      : {};
  const agentId = typeof payload.agent_id === "string" ? payload.agent_id : undefined;
  const action = typeof payload.action === "string" ? payload.action : undefined;
  const targetId =
    typeof params.targetId === "string"
      ? params.targetId
      : typeof payload.targetId === "string"
        ? payload.targetId
        : undefined;
  return agentId && action && targetId
    ? `${command.name}|${agentId}|${action}|${targetId}`
    : undefined;
}

export function alignApprovedCommandsToProposals(
  approvedCommands: ControlPlaneCommand[],
  proposalCommands: ControlPlaneCommand[],
): ControlPlaneCommand[] {
  if (approvedCommands.length === 0 || proposalCommands.length === 0) {
    return [];
  }

  const proposalByKey = new Map(
    proposalCommands.map((command) => [commandDedupKey(command), command] as const),
  );
  const proposalByActorActionTarget = uniqueCommandMap(
    proposalCommands,
    commandActorActionTargetKey,
  );
  const aligned: ControlPlaneCommand[] = [];
  const seen = new Set<string>();
  for (const command of approvedCommands) {
    const key = commandDedupKey(command);
    if (seen.has(key)) {
      continue;
    }
    const actorActionTargetKey = commandActorActionTargetKey(command);
    const matched = proposalByKey.get(key) ??
      (actorActionTargetKey ? proposalByActorActionTarget.get(actorActionTargetKey) : undefined);
    if (!matched) {
      continue;
    }
    seen.add(key);
    aligned.push(matched);
  }
  return aligned;
}

function uniqueCommandMap(
  commands: ControlPlaneCommand[],
  keyOf: (command: ControlPlaneCommand) => string | undefined,
): Map<string, ControlPlaneCommand> {
  const map = new Map<string, ControlPlaneCommand>();
  const duplicates = new Set<string>();
  for (const command of commands) {
    const key = keyOf(command);
    if (!key || duplicates.has(key)) continue;
    if (map.has(key)) {
      map.delete(key);
      duplicates.add(key);
      continue;
    }
    map.set(key, command);
  }
  return map;
}
