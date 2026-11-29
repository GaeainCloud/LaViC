import type { RuntimeAgentConfig } from "../schemas/runtime.js";

/** Shared by startup, app assembly and reconnect, before any connection is changed. */
export function assertV1Mode(mode?: string): "v1" | "legacy-v1" {
  if (mode !== undefined && mode !== "v1" && mode !== "legacy-v1") {
    throw new Error(`CONTROL_PLANE_MODE_DISABLED: ${mode}; only SimulationGateway v1 or explicit legacy-v1 is enabled`);
  }
  return mode === "legacy-v1" ? "legacy-v1" : "v1";
}

export function resolveV1Config(config: RuntimeAgentConfig["controlPlane"]) {
  assertV1Mode(config.mode);
  const hubUrl = new URL(config.hubUrl ?? config.baseUrl).toString().replace(/\/+$/, "");
  if (config.hubUrl && new URL(config.baseUrl).toString().replace(/\/+$/, "") !== hubUrl) {
    throw new Error("V1_URL_CONFLICT: baseUrl is a Hub URL alias and must equal hubUrl");
  }
  if (!config.hubManagerUrl) {
    throw new Error("V1_HUB_MANAGER_REQUIRED: configure hubManagerUrl; manager ports cannot be inferred");
  }
  const hubManagerUrl = new URL(config.hubManagerUrl).toString().replace(/\/+$/, "");
  for (const value of [hubUrl, hubManagerUrl]) {
    if (!["http:", "https:"].includes(new URL(value).protocol)) {
      throw new Error("V1_URL_INVALID: expected HTTP(S) endpoint");
    }
  }
  return { hubUrl, hubManagerUrl, wsUrl: config.wsUrl, iffcode: config.iffcode };
}
