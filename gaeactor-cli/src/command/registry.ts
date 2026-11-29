import type { ZodTypeAny } from "zod";

import { commandPayloadSchemas, type CommandName } from "../schemas/command.js";

export type AdapterKey = "env-ipc" | "hub-http";

export type CommandDefinition = {
  name: CommandName;
  description: string;
  adapterKey: AdapterKey;
  legacyMethod: string;
  requiredScopes: string[];
  payloadSchema: ZodTypeAny;
};

const commandDefinitions = [
  {
    name: "environment.query.overview",
    description: "Fetch normalized environment overview information.",
    adapterKey: "env-ipc",
    legacyMethod: "getOverview",
    requiredScopes: ["environment.read"],
  },
  {
    name: "environment.patch.apply.weather",
    description: "Write a custom weather model into the environment service.",
    adapterKey: "env-ipc",
    legacyMethod: "setCustomWeather",
    requiredScopes: ["environment.write"],
  },
  {
    name: "environment.query.collision",
    description: "Run a collision query against the environment service.",
    adapterKey: "env-ipc",
    legacyMethod: "checkCollision",
    requiredScopes: ["environment.read"],
  },
  {
    name: "world.entity.query.loaded",
    description: "Fetch loaded entity and instance information.",
    adapterKey: "hub-http",
    legacyMethod: "getHandleInfos",
    requiredScopes: ["world.read"],
  },
  {
    name: "world.entity.query.runtime",
    description: "Fetch runtime state for selected entities.",
    adapterKey: "hub-http",
    legacyMethod: "HandleAgentQueryRunning",
    requiredScopes: ["world.read"],
  },
  {
    name: "world.entity.command.action",
    description: "Send an action command to an entity or a group.",
    adapterKey: "hub-http",
    legacyMethod: "checkActionScript",
    requiredScopes: ["world.write"],
  },
  {
    name: "simulation.runtime.speed.set",
    description: "Set runtime speed through the legacy hub controller.",
    adapterKey: "hub-http",
    legacyMethod: "progressCtrl",
    requiredScopes: ["simulation.write"],
  },
  {
    name: "events.query.page",
    description: "Query paged event data from the legacy backend.",
    adapterKey: "hub-http",
    legacyMethod: "EventsPageQueryRunning",
    requiredScopes: ["events.read"],
  },
] as const satisfies ReadonlyArray<Omit<CommandDefinition, "payloadSchema">>;

export const commandRegistry: ReadonlyArray<CommandDefinition> =
  commandDefinitions.map((definition) => ({
    ...definition,
    payloadSchema: commandPayloadSchemas[definition.name],
  }));

export function listCommandDefinitions(): ReadonlyArray<CommandDefinition> {
  return commandRegistry;
}

export function getCommandDefinition(
  name: string,
): CommandDefinition | undefined {
  return commandRegistry.find((definition) => definition.name === name);
}
