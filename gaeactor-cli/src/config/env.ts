import path from "node:path";

export type AppConfig = {
  host: string;
  port: number;
  logLevel: string;
  auditFilePath: string;
  envSocketPath: string;
  envRequestTimeoutMs: number;
  hubBaseUrl?: string;
  hubAutoDiscover?: boolean;
  hubTimeoutMs: number;
  coreBaseUrl?: string;
  coreTimeoutMs: number;
  /** Persistent secret used only to authenticate opaque contextRef values. */
  simulationGatewayContextSecret?: string;
};

function parseNumber(value: string | undefined, fallback: number): number {
  const parsed = Number(value);
  return Number.isFinite(parsed) && parsed > 0 ? parsed : fallback;
}

export function loadConfig(): AppConfig {
  return {
    host: process.env.HOST ?? "127.0.0.1",
    port: parseNumber(process.env.PORT, 3013),
    logLevel: process.env.LOG_LEVEL ?? "info",
    auditFilePath:
      process.env.AUDIT_FILE_PATH ??
      path.join(process.cwd(), ".runtime", "audit.ndjson"),
    envSocketPath:
      process.env.GAEACTOR_ENV_SOCKET_PATH ?? "/tmp/gaeactor-env-svc",
    envRequestTimeoutMs: parseNumber(process.env.GAEACTOR_ENV_TIMEOUT_MS, 2000),
    hubBaseUrl:
      process.env.GAEACTOR_HUB_BASE_URL ?? "http://127.0.0.1:18087",
    hubAutoDiscover: process.env.GAEACTOR_HUB_AUTO_DISCOVER !== "0",
    hubTimeoutMs: parseNumber(process.env.GAEACTOR_HUB_TIMEOUT_MS, 3000),
    coreBaseUrl:
      process.env.LAVIC_CORE_BASE_URL ?? "http://127.0.0.1:7982",
    coreTimeoutMs: parseNumber(process.env.LAVIC_CORE_TIMEOUT_MS, 3000),
    simulationGatewayContextSecret: process.env.SIMULATION_GATEWAY_CONTEXT_SECRET,
  };
}
