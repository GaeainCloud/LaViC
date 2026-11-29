import { EnvIpcClient, type EnvIpcClientOptions } from "./adapters/env-ipc/client.js";
import { mapEnvCommandToLegacy, mapEnvResponseToResult } from "./adapters/env-ipc/mapper.js";
import { commandError } from "./command/errors.js";
import { createCommandResult } from "./command/result.js";
import type { ValidatedCommandEnvelope } from "./schemas/command.js";
import type { CommandResultEnvelope } from "./schemas/result.js";
import type { CommandAdapter } from "./routing/router.js";

export class EnvIpcAdapter implements CommandAdapter {
  private readonly client: EnvIpcClient;

  constructor(options: EnvIpcClientOptions) {
    this.client = new EnvIpcClient(options);
  }

  adapterName(): string {
    return "EnvIpcAdapter";
  }

  backendName(): string {
    return "legacy-cpp";
  }

  supportedCommands(): string[] {
    return [
      "environment.query.overview",
      "environment.patch.apply.weather",
      "environment.query.collision",
    ];
  }

  isConfigured(): boolean {
    return Boolean(this.client.getTarget());
  }

  async execute(
    command: ValidatedCommandEnvelope,
  ): Promise<CommandResultEnvelope> {
    const request = mapEnvCommandToLegacy(command);
    const target = this.client.getTarget();

    if (command.execution.dry_run) {
      return mapEnvResponseToResult(command, request, { request }, target);
    }

    try {
      const response = await this.client.call(request.method, request.params);
      return mapEnvResponseToResult(command, request, response.result, target);
    } catch (error) {
      return createCommandResult(command, {
        accepted: false,
        status: "failed",
        handled_by: "env.ipc",
        trace: {
          adapter: this.adapterName(),
          legacy_method: request.method,
          target,
        },
        errors: [
          commandError("backend_timeout", "Environment IPC request failed", {
            command: command.name,
            cause: error instanceof Error ? error.message : String(error),
            target,
          }),
        ],
      });
    }
  }
}
