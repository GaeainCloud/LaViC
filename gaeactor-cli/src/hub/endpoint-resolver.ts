import fs from "node:fs";
import path from "node:path";

export interface HubBaseUrlResolver {
  currentBaseUrl(): string | undefined;
}

export type HubEndpointResolverOptions = {
  configuredBaseUrl?: string;
  autoDiscover?: boolean;
  procRoot?: string;
  cacheTtlMs?: number;
  now?: () => number;
};

type HubCandidate = {
  baseUrl: string;
  groupName: string;
  startTicks: number;
  staticGroup: boolean;
};

export class HubEndpointResolver implements HubBaseUrlResolver {
  readonly #options: HubEndpointResolverOptions;
  #cached: { expiresAt: number; baseUrl?: string } | undefined;

  constructor(options: HubEndpointResolverOptions) {
    this.#options = options;
  }

  currentBaseUrl(): string | undefined {
    if (!this.#options.autoDiscover) {
      return this.#options.configuredBaseUrl;
    }

    const now = this.#options.now?.() ?? Date.now();
    if (this.#cached && now < this.#cached.expiresAt) {
      return this.#cached.baseUrl;
    }

    const discovered = discoverHubBaseUrlFromProc(this.#options.procRoot);
    const baseUrl = discovered ?? this.#options.configuredBaseUrl;
    this.#cached = {
      baseUrl,
      expiresAt: now + (this.#options.cacheTtlMs ?? 1000),
    };
    return baseUrl;
  }
}

export function discoverHubBaseUrlFromProc(procRoot = "/proc"): string | undefined {
  let entries: string[];
  try {
    entries = fs.readdirSync(procRoot);
  } catch {
    return undefined;
  }

  const candidates: HubCandidate[] = [];
  for (const entry of entries) {
    if (!/^\d+$/.test(entry)) continue;
    const procDir = path.join(procRoot, entry);
    const candidate = candidateFromCmdline(
      readCmdline(path.join(procDir, "cmdline")),
      readStartTicks(path.join(procDir, "stat")),
    );
    if (candidate) candidates.push(candidate);
  }

  candidates.sort((left, right) => {
    if (left.staticGroup !== right.staticGroup) {
      return left.staticGroup ? 1 : -1;
    }
    return right.startTicks - left.startTicks;
  });
  return candidates[0]?.baseUrl;
}

function candidateFromCmdline(args: string[], startTicks: number): HubCandidate | undefined {
  const commandIndex = args.findIndex(
    (arg) => path.basename(arg) === "gaeactor-hub-manager",
  );
  if (commandIndex < 0) return undefined;

  const [groupName, rawHost, managerHttpPort, , hubHttpPort] = args.slice(commandIndex + 1);
  if (!groupName || !rawHost || !isPort(managerHttpPort) || !isPort(hubHttpPort)) {
    return undefined;
  }

  const host = rawHost === "0.0.0.0" ? "127.0.0.1" : rawHost;
  return {
    baseUrl: `http://${host}:${hubHttpPort}`,
    groupName,
    startTicks,
    staticGroup: groupName === "static",
  };
}

function readCmdline(filePath: string): string[] {
  try {
    return fs.readFileSync(filePath, "utf8").split("\0").filter(Boolean);
  } catch {
    return [];
  }
}

function readStartTicks(filePath: string): number {
  try {
    const raw = fs.readFileSync(filePath, "utf8");
    const fields = raw.slice(raw.lastIndexOf(")") + 2).trim().split(/\s+/);
    const value = Number(fields[19]);
    return Number.isFinite(value) ? value : 0;
  } catch {
    return 0;
  }
}

function isPort(value: string | undefined): value is string {
  const port = Number(value);
  return Number.isInteger(port) && port > 0 && port <= 65535;
}
