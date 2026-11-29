import { tmpdir } from "node:os";
import path from "node:path";
import { promises as fs } from "node:fs";

import { describe, expect, it } from "vitest";

import { discoverV1ControlPlaneFromProc, discoverAllV1ControlPlanesFromProc } from "../../src/control-plane/v1-discovery.js";

describe("discoverV1ControlPlaneFromProc", () => {
  it("prefers the newest dynamic gaeactor group over static ports", async () => {
    const root = await fs.mkdtemp(path.join(tmpdir(), "v1-proc-"));
    try {
      await writeProc(root, {
        pid: 100,
        startTicks: 5000,
        args: [
          "./gaeactor-hub-manager",
          "static",
          "0.0.0.0",
          "19089",
          "19092",
          "19088",
          "31769",
          "31770",
          "127.0.0.1",
          "16379",
          "redis-discovery-fixture-only",
        ],
      });
      await writeProc(root, {
        pid: 200,
        startTicks: 4000,
        args: [
          "./gaeactor-hub-manager",
          "sr_233091314063998976",
          "127.0.0.1",
          "30005",
          "30006",
          "30001",
          "30002",
          "30003",
          "127.0.0.1",
          "16379",
          "redis-discovery-fixture-only",
        ],
      });

      expect(discoverAllV1ControlPlanesFromProc(root).map(g=>g.groupName)).toEqual(['sr_233091314063998976','static']);
      expect(discoverV1ControlPlaneFromProc(root)).toEqual({
        groupName: "sr_233091314063998976",
        pid: 200,
        hubUrl: "http://127.0.0.1:30001",
        hubManagerUrl: "http://127.0.0.1:30005",
        wsUrl: "ws://127.0.0.1:30002",
      });
    } finally {
      await fs.rm(root, { recursive: true, force: true });
    }
  });

  it("falls back to static when no dynamic group is running", async () => {
    const root = await fs.mkdtemp(path.join(tmpdir(), "v1-proc-"));
    try {
      await writeProc(root, {
        pid: 100,
        startTicks: 5000,
        args: [
          "./gaeactor-hub-manager",
          "static",
          "0.0.0.0",
          "19089",
          "19092",
          "19088",
          "31769",
          "31770",
        ],
      });

      expect(discoverV1ControlPlaneFromProc(root)).toMatchObject({
        groupName: "static",
        hubUrl: "http://127.0.0.1:19088",
        hubManagerUrl: "http://127.0.0.1:19089",
        wsUrl: "ws://127.0.0.1:31769",
      });
    } finally {
      await fs.rm(root, { recursive: true, force: true });
    }
  });
});

async function writeProc(
  root: string,
  input: { pid: number; startTicks: number; args: string[] },
) {
  const dir = path.join(root, String(input.pid));
  await fs.mkdir(dir, { recursive: true });
  await fs.writeFile(path.join(dir, "cmdline"), `${input.args.join("\0")}\0`);
  await fs.writeFile(path.join(dir, "stat"), statLine(input.pid, input.startTicks));
}

function statLine(pid: number, startTicks: number) {
  const fieldsAfterComm = [
    "S",
    "1",
    "1",
    "1",
    "0",
    "-1",
    "4194560",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "0",
    "20",
    "0",
    "1",
    "0",
    String(startTicks),
  ];
  return `${pid} (gaeactor-hub-manager) ${fieldsAfterComm.join(" ")}`;
}
