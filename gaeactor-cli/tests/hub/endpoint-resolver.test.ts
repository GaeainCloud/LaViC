import fs from "node:fs";
import os from "node:os";
import path from "node:path";

import { afterEach, describe, expect, it } from "vitest";

import {
  discoverHubBaseUrlFromProc,
  HubEndpointResolver,
} from "../../src/hub/endpoint-resolver.js";

const temporaryRoots: string[] = [];

afterEach(() => {
  for (const root of temporaryRoots.splice(0)) {
    fs.rmSync(root, { recursive: true, force: true });
  }
});

function fakeManager(
  procRoot: string,
  pid: number,
  groupName: string,
  hubPort: number,
  startTicks: number,
): void {
  const procDir = path.join(procRoot, String(pid));
  fs.mkdirSync(procDir, { recursive: true });
  fs.writeFileSync(
    path.join(procDir, "cmdline"),
    [
      "./gaeactor-hub-manager",
      groupName,
      "0.0.0.0",
      String(hubPort + 4),
      String(hubPort + 5),
      String(hubPort),
      String(hubPort + 1),
    ].join("\0"),
  );
  const fields = Array.from({ length: 22 }, () => "0");
  fields[0] = "S";
  fields[19] = String(startTicks);
  fs.writeFileSync(path.join(procDir, "stat"), `${pid} (manager) ${fields.join(" ")}`);
}

describe("HubEndpointResolver", () => {
  it("prefers the newest non-static running group", () => {
    const procRoot = fs.mkdtempSync(path.join(os.tmpdir(), "gaeactor-proc-"));
    temporaryRoots.push(procRoot);
    fakeManager(procRoot, 10, "static", 19088, 300);
    fakeManager(procRoot, 11, "sr_old", 28001, 100);
    fakeManager(procRoot, 12, "sr_current", 30001, 200);

    expect(discoverHubBaseUrlFromProc(procRoot)).toBe("http://127.0.0.1:30001");
  });

  it("falls back to the configured Hub when no manager is discoverable", () => {
    const procRoot = fs.mkdtempSync(path.join(os.tmpdir(), "gaeactor-proc-"));
    temporaryRoots.push(procRoot);
    const resolver = new HubEndpointResolver({
      configuredBaseUrl: "http://127.0.0.1:19088",
      autoDiscover: true,
      procRoot,
    });

    expect(resolver.currentBaseUrl()).toBe("http://127.0.0.1:19088");
  });
});
