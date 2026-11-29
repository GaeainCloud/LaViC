import { getCommandDefinition, type AdapterKey } from "../command/registry.js";
import { CommandRoutingError } from "../command/errors.js";
import type { ValidatedCommandEnvelope } from "../schemas/command.js";
import type { CommandResultEnvelope } from "../schemas/result.js";

export interface CommandAdapter {
  adapterName(): string;
  backendName(): string;
  supportedCommands(): string[];
  isConfigured(): boolean;
  execute(command: ValidatedCommandEnvelope): Promise<CommandResultEnvelope>;
}

export function routeCommand(
  command: ValidatedCommandEnvelope,
  adapters: Map<AdapterKey, CommandAdapter>,
): CommandAdapter {
  const definition = getCommandDefinition(command.name);
  if (!definition) {
    throw new CommandRoutingError("invalid_command", "Command is not registered", {
      command: command.name,
    });
  }

  const adapter = adapters.get(definition.adapterKey);
  if (!adapter) {
    throw new CommandRoutingError(
      "capability_missing",
      "No adapter is registered for command",
      {
        command: command.name,
        adapterKey: definition.adapterKey,
      },
    );
  }

  if (!adapter.supportedCommands().includes(command.name)) {
    throw new CommandRoutingError(
      "unsupported",
      "Registered adapter does not support command",
      {
        command: command.name,
        adapter: adapter.adapterName(),
      },
    );
  }

  return adapter;
}
