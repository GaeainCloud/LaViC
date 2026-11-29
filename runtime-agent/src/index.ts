import { promises as fs } from "node:fs";
import { existsSync } from "node:fs";
import path from "node:path";
import { dirname } from "node:path";
import { fileURLToPath } from "node:url";

import JSON5 from "json5";

import { createApp } from "./app.js";
import { assertV1Mode, resolveV1Config } from "./control-plane/v1-config.js";
import { LegacyV1ControlPlane } from "./control-plane/legacy-v1.js";
import { discoverV1ControlPlaneFromProc } from "./control-plane/v1-discovery.js";
import {
  runtimeAgentConfigSchema,
  type RuntimeAgentConfig,
} from "./schemas/runtime.js";

function resolveConfigPath() {
  if (process.env.RUNTIME_AGENT_CONFIG_PATH) {
    return path.resolve(process.cwd(), process.env.RUNTIME_AGENT_CONFIG_PATH);
  }
  const packageRoot = resolvePackageRoot();
  const localConfig = path.join(packageRoot, "examples", "runtime-agent.config.local.json5");
  if (existsSync(localConfig)) {
    return localConfig;
  }
  return path.join(packageRoot, "examples", "runtime-agent.config.json5");
}

function resolvePackageRoot() {
  let dir = dirname(fileURLToPath(import.meta.url));
  for (let index = 0; index < 6; index += 1) {
    if (existsSync(path.join(dir, "package.json"))) {
      return dir;
    }
    const parent = path.dirname(dir);
    if (parent === dir) break;
    dir = parent;
  }
  return process.cwd();
}

async function loadConfig(configPath = resolveConfigPath()): Promise<RuntimeAgentConfig> {
  const rawConfig = await fs.readFile(configPath, "utf8");
  const parsed = JSON5.parse(rawConfig) as Record<string, unknown>;
  const merged = {
    ...parsed,
    server: {
      ...(parsed.server as Record<string, unknown> | undefined),
      host: process.env.HOST ?? (parsed.server as { host?: string } | undefined)?.host,
      port: process.env.PORT
        ? Number(process.env.PORT)
        : (parsed.server as { port?: number } | undefined)?.port,
    },
    controlPlane: {
      ...((parsed.controlPlane as Record<string, unknown> | undefined) ?? {}),
      baseUrl:
        process.env.CONTROL_PLANE_BASE_URL ??
        (parsed.controlPlane as { baseUrl?: string } | undefined)?.baseUrl ??
        process.env.CONTROL_PLANE_HUB_URL ??
        (parsed.controlPlane as { hubUrl?: string } | undefined)?.hubUrl ??
        "http://127.0.0.1:19088",
      requestTimeoutMs: process.env.CONTROL_PLANE_REQUEST_TIMEOUT_MS
        ? Number(process.env.CONTROL_PLANE_REQUEST_TIMEOUT_MS)
        : (parsed.controlPlane as { requestTimeoutMs?: number } | undefined)
          ?.requestTimeoutMs,
      reconnectDelayMs: process.env.CONTROL_PLANE_RECONNECT_DELAY_MS
        ? Number(process.env.CONTROL_PLANE_RECONNECT_DELAY_MS)
        : (parsed.controlPlane as { reconnectDelayMs?: number } | undefined)
          ?.reconnectDelayMs,
      mode:
        process.env.CONTROL_PLANE_MODE ??
        (parsed.controlPlane as { mode?: string } | undefined)?.mode,
      hubUrl:
        process.env.CONTROL_PLANE_HUB_URL ||
        (parsed.controlPlane as { hubUrl?: string } | undefined)?.hubUrl ||
        process.env.CONTROL_PLANE_BASE_URL ||
        (parsed.controlPlane as { baseUrl?: string } | undefined)?.baseUrl ||
        undefined,
      hubManagerUrl:
        process.env.CONTROL_PLANE_HUB_MANAGER_URL || (parsed.controlPlane as { hubManagerUrl?: string } | undefined)?.hubManagerUrl || undefined,
      wsUrl:
        process.env.CONTROL_PLANE_WS_URL || (parsed.controlPlane as { wsUrl?: string } | undefined)?.wsUrl || undefined,
      lavicBaseUrl:
        process.env.LAVIC_CORE_URL || (parsed.controlPlane as { lavicBaseUrl?: string } | undefined)?.lavicBaseUrl || undefined,
      iffcode:
        process.env.CONTROL_PLANE_IFFCODE || (parsed.controlPlane as { iffcode?: string } | undefined)?.iffcode || undefined,
    },
    llm: {
      ...((parsed.llm as Record<string, unknown> | undefined) ?? {}),
      provider:
        process.env.RUNTIME_AGENT_LLM_PROVIDER ??
        (parsed.llm as { provider?: string } | undefined)?.provider,
      baseUrl:
        process.env.RUNTIME_AGENT_LLM_BASE_URL ??
        (parsed.llm as { baseUrl?: string } | undefined)?.baseUrl,
      apiKeyEnv:
        process.env.RUNTIME_AGENT_LLM_API_KEY_ENV ??
        (parsed.llm as { apiKeyEnv?: string } | undefined)?.apiKeyEnv,
      apiKey:
        process.env.RUNTIME_AGENT_LLM_API_KEY ||
        (parsed.llm as { apiKey?: string } | undefined)?.apiKey ||
        undefined,
      temperature: process.env.RUNTIME_AGENT_LLM_TEMPERATURE
        ? Number(process.env.RUNTIME_AGENT_LLM_TEMPERATURE)
        : (parsed.llm as { temperature?: number } | undefined)?.temperature,
      thinkingMode:
        process.env.RUNTIME_AGENT_LLM_THINKING_MODE ??
        (parsed.llm as { thinkingMode?: string } | undefined)?.thinkingMode,
      maxCompletionTokens: process.env.RUNTIME_AGENT_LLM_MAX_COMPLETION_TOKENS
        ? Number(process.env.RUNTIME_AGENT_LLM_MAX_COMPLETION_TOKENS)
        : (parsed.llm as { maxCompletionTokens?: number } | undefined)
          ?.maxCompletionTokens,
    },
    models: {
      ...((parsed.models as Record<string, unknown> | undefined) ?? {}),
      defaults: {
        ...(((parsed.models as { defaults?: Record<string, unknown> } | undefined)
          ?.defaults as Record<string, unknown> | undefined) ?? {}),
        planner:
          process.env.RUNTIME_AGENT_LLM_PLANNER_MODEL ??
          ((parsed.models as { defaults?: { planner?: string } } | undefined)
            ?.defaults?.planner),
        reviewer:
          process.env.RUNTIME_AGENT_LLM_REVIEWER_MODEL ??
          ((parsed.models as { defaults?: { reviewer?: string } } | undefined)
            ?.defaults?.reviewer),
        extractor:
          process.env.RUNTIME_AGENT_LLM_EXTRACTOR_MODEL ??
          ((parsed.models as { defaults?: { extractor?: string } } | undefined)
            ?.defaults?.extractor),
      },
    },
    logging: {
      ...((parsed.logging as Record<string, unknown> | undefined) ?? {}),
      auditFilePath:
        process.env.RUNTIME_AGENT_AUDIT_FILE ??
        (parsed.logging as { auditFilePath?: string } | undefined)?.auditFilePath,
    },
    workspaces: {
      ...(parsed.workspaces as Record<string, unknown> | undefined),
      root:
        process.env.RUNTIME_AGENT_WORKSPACE_ROOT ??
        (parsed.workspaces as { root?: string } | undefined)?.root ??
        path.join(process.cwd(), "examples"),
    },
  };

  const config = runtimeAgentConfigSchema.parse(merged);
  assertV1Mode(config.controlPlane.mode);
  maybeApplyV1Discovery(config);
  resolveV1Config(config.controlPlane);
  return config;
}

function maybeApplyV1Discovery(config: RuntimeAgentConfig): void {
  const mode = config.controlPlane.mode ?? "v1";
  if (mode !== "v1") return;
  // Discovery is opt-in; never silently move a configured runtime to another battle.
  if (process.env.CONTROL_PLANE_AUTO_DISCOVER_V1 !== "1") return;

  const discovered = discoverV1ControlPlaneFromProc();
  if (!discovered || discovered.groupName === "static") return;

  config.controlPlane.baseUrl = discovered.hubUrl;
  config.controlPlane.hubUrl = discovered.hubUrl;
  config.controlPlane.hubManagerUrl = discovered.hubManagerUrl;
  config.controlPlane.wsUrl = discovered.wsUrl;
  console.log(
    `GaeactorEngine v1 自动发现动态组 ${discovered.groupName} ` +
      `(Hub: ${discovered.hubUrl}, Manager: ${discovered.hubManagerUrl}, WS: ${discovered.wsUrl})`,
  );
}

async function main() {
  const configPath = resolveConfigPath();
  const config = await loadConfig(configPath);

  // Startup health check: verify control plane is reachable
  const cpMode = assertV1Mode(config.controlPlane.mode);
  if (cpMode === "v1") {
    const hubUrl = config.controlPlane.hubUrl;
    const hubManagerUrl = config.controlPlane.hubManagerUrl;
    if (!hubUrl || !hubManagerUrl) {
      console.warn("WARNING: CONTROL_PLANE_MODE=v1 but hubUrl/hubManagerUrl not configured.");
      console.warn("  Set env vars CONTROL_PLANE_HUB_URL + CONTROL_PLANE_HUB_MANAGER_URL,");
      console.warn("  or add hubUrl/hubManagerUrl to controlPlane config.");
    } else {
      const v1Cp = new LegacyV1ControlPlane({
        hubUrl,
        hubManagerUrl,
        recordSig: "v1-startup-check",
        requestTimeoutMs: config.controlPlane.requestTimeoutMs,
      });
      try {
        const v1Health = await v1Cp.healthCheck();
        if (!v1Health.ok) {
          console.warn(`WARNING: GaeactorEngine v1 不可达: ${v1Health.error}`);
          console.warn(`  Hub:        ${hubUrl}`);
          console.warn(`  Hub-Mgr:    ${hubManagerUrl}`);
        } else {
          console.log(`GaeactorEngine v1 已连接 (Hub: ${hubUrl}, Manager: ${hubManagerUrl})`);
        }
      } finally {
        v1Cp.close();
      }
    }
  }

  const app = createApp(config, { configPath });
  await app.listen({
    host: config.server.host,
    port: config.server.port,
  });
}

main().catch((error) => {
  console.error(error);
  process.exitCode = 1;
});
