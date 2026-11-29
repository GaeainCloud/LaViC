import fs from "node:fs";

import type { CommandAdapter } from "../routing/router.js";
import { listCommandDefinitions } from "../command/registry.js";
import type { Dispatcher } from "../routing/dispatcher.js";
import type { AppConfig } from "../config/env.js";

export type CapabilitySnapshot = {
  backend: string;
  version: string;
  capabilities: Record<string, boolean>;
};

export type RuntimeCapabilitySnapshot = CapabilitySnapshot & {
  runtime: {
    snapshot: boolean;
    events: boolean;
    batch_dispatch: boolean;
    audit_tick: boolean;
    schema_lookup: boolean;
  };
  health: {
    envSocket: boolean;
    hubBaseUrl: boolean;
  };
};

export function buildCapabilitySnapshot(
  adapters: Map<string, CommandAdapter>,
): CapabilitySnapshot {
  const capabilities = Object.fromEntries(
    listCommandDefinitions().map((definition) => {
      const adapter = adapters.get(definition.adapterKey);
      const supported = Boolean(
        adapter &&
          adapter.isConfigured() &&
          adapter.supportedCommands().includes(definition.name),
      );
      return [definition.name, supported];
    }),
  );

  return {
    backend: "legacy-cpp",
    version: "v1",
    capabilities,
  };
}

export function buildRuntimeCapabilitySnapshot(
  config: AppConfig,
  dispatcher: Dispatcher,
): RuntimeCapabilitySnapshot {
  const snapshot = dispatcher.getCapabilitySnapshot();

  return {
    ...snapshot,
    runtime: {
      snapshot: true,
      events: true,
      batch_dispatch: true,
      audit_tick: true,
      schema_lookup: true,
    },
    health: {
      envSocket: fs.existsSync(config.envSocketPath),
      hubBaseUrl: Boolean(config.hubBaseUrl),
    },
  };
}
