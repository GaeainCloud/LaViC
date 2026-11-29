import fs from "node:fs";
import path from "node:path";

export interface DiscoveredV1ControlPlane {
  groupName: string;
  pid: number;
  hubUrl: string;
  hubManagerUrl: string;
  wsUrl: string;
}

type Candidate = DiscoveredV1ControlPlane & {
  startTicks: number;
  staticGroup: boolean;
};

export function discoverV1ControlPlaneFromProc(
  procRoot = "/proc",
): DiscoveredV1ControlPlane | null {
  return discoverAllV1ControlPlanesFromProc(procRoot)[0] ?? null;
}

export function discoverAllV1ControlPlanesFromProc(procRoot = "/proc"): DiscoveredV1ControlPlane[] {
  let entries: string[];
  try {
    entries = fs.readdirSync(procRoot);
  } catch {
    return [];
  }

  const candidates: Candidate[] = [];
  for (const entry of entries) {
    if (!/^\d+$/.test(entry)) continue;
    const pid = Number(entry);
    const procDir = path.join(procRoot, entry);
    const cmdline = readCmdline(path.join(procDir, "cmdline"));
    const candidate = candidateFromCmdline(pid, cmdline, readStartTicks(path.join(procDir, "stat")));
    if (candidate) {
      candidates.push(candidate);
    }
  }

  candidates.sort((left, right) => {
    if (left.staticGroup !== right.staticGroup) {
      return left.staticGroup ? 1 : -1;
    }
    return right.startTicks - left.startTicks;
  });
  return candidates.map(({ groupName, pid, hubUrl, hubManagerUrl, wsUrl }) => ({ groupName, pid, hubUrl, hubManagerUrl, wsUrl }));
}

function candidateFromCmdline(
  pid: number,
  args: string[],
  startTicks: number,
): Candidate | null {
  const commandIndex = args.findIndex(
    (arg) => path.basename(arg) === "gaeactor-hub-manager",
  );
  if (commandIndex < 0) return null;

  const params = args.slice(commandIndex + 1);
  if (params.length < 6) return null;

  const [groupName, rawHost, managerHttpPort, , hubHttpPort, hubWsPort] = params;
  if (!groupName || !rawHost) return null;
  if (!isPort(managerHttpPort) || !isPort(hubHttpPort) || !isPort(hubWsPort)) {
    return null;
  }

  const address = ["0.0.0.0", "::"].includes(rawHost) ? "127.0.0.1" : rawHost;
  const host = address.includes(":") && !address.startsWith("[") ? `[${address}]` : address;
  return {
    groupName,
    pid,
    startTicks,
    staticGroup: groupName === "static",
    hubUrl: `http://${host}:${hubHttpPort}`,
    hubManagerUrl: `http://${host}:${managerHttpPort}`,
    wsUrl: `ws://${host}:${hubWsPort}`,
  };
}

function readCmdline(filePath: string): string[] {
  try {
    return fs
      .readFileSync(filePath, "utf8")
      .split("\0")
      .filter((part) => part.length > 0);
  } catch {
    return [];
  }
}

function readStartTicks(filePath: string): number {
  try {
    const raw = fs.readFileSync(filePath, "utf8");
    const afterComm = raw.slice(raw.lastIndexOf(")") + 2);
    const parts = afterComm.trim().split(/\s+/);
    const ticks = Number(parts[19]);
    return Number.isFinite(ticks) ? ticks : 0;
  } catch {
    return 0;
  }
}

function isPort(value: string | undefined): value is string {
  const port = Number(value);
  return Number.isInteger(port) && port > 0 && port <= 65535;
}
