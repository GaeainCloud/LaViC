import { describe, expect, it, vi } from "vitest";
import { localEngineGroups, readFixedEngine } from "../../src/control-plane/fixed-engine-read.js";

const group = { groupName: "sr_current", pid: 12, hubUrl: "http://127.0.0.1:30001", hubManagerUrl: "http://127.0.0.1:30005", wsUrl: "ws://127.0.0.1:30002" };

describe("fixed local engine read", () => {
  it("reads only the live state of a discovered local engine", async () => {
    const read = vi.fn(async () => ({ ok: true, json: async () => ({ agents: [{ agentId: "one", iffcode: 123, campSig: "camp-a", status: "running", secret: "omit" }] }) }));
    const result = await readFixedEngine(group, read as unknown as typeof fetch);
    expect(read).toHaveBeenCalledWith("http://127.0.0.1:30001/AgentRuntimeState", expect.objectContaining({ method: "GET", redirect: "error" }));
    expect(result).toEqual({ ok: true, instanceCount: 1, instances: [{ agentId: "one", iffcode: "123", campSig: "camp-a", status: "running" }] });
  });
  it("filters remote and credentialed process addresses", () => {
    expect(localEngineGroups([group, { ...group, hubUrl: "http://10.0.0.1:30001" }, { ...group, hubUrl: "http://user:pass@127.0.0.1:30001" }])).toEqual([group]);
  });
});
