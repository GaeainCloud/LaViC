import { describe, expect, it } from "vitest";
import {
  InMemoryApprovalTaskClient,
} from "../../src/runtime/approval-task-client.js";
import type { ApprovalTaskPayload } from "../../src/runtime/permission-arbiter.js";

function makePayload(overrides: Partial<ApprovalTaskPayload> = {}): ApprovalTaskPayload {
  return {
    approvalType: "high_risk_executor",
    agentRunId: "run-001",
    requestingAgentId: "agent-001",
    requiredAuthority: "human_required",
    taskGoalPatch: {
      op: "create",
      taskGoalId: "tg-001",
      parentGlobalGoalId: "global-001",
      ownerAgentId: "agent-001",
      group: "group-alpha",
      authorityLevel: "frontline",
      objective: "Test objective",
      executorId: "exec-001",
      executorParams: {},
      preconditions: {},
      successCriteria: {},
      dependsOn: [],
      priority: 50,
      trigger: { type: "immediate" as const },
      sourceAgentRunId: "run-001",
      reason: "Test",
    },
    worldSnapshotHash: "snap-abc",
    taskGoalGraphRevision: 5,
    executorCatalogVersion: "cat-v1",
    agentContractHash: "contract-abc",
    reason: "Test reason",
    options: ["approve", "reject"],
    ...overrides,
  } as ApprovalTaskPayload;
}

describe("approval-task-client", () => {
  // AP-01: Create approval task
  it("AP-01: creates an approval task and returns taskId", async () => {
    const client = new InMemoryApprovalTaskClient();
    const result = await client.createApprovalTask(makePayload());

    expect(result.status).toBe("created");
    expect(result.taskId).toBeDefined();
    expect(result.taskId).toContain("approval-");
  });

  // AP-02: Pending result
  it("AP-02: returns pending for unresolved task", async () => {
    const client = new InMemoryApprovalTaskClient();
    const { taskId } = await client.createApprovalTask(makePayload());

    const result = await client.getApprovalResult(taskId);
    expect(result.status).toBe("pending");
  });

  // AP-03: Approved result
  it("AP-03: returns approved after setting approval", async () => {
    const client = new InMemoryApprovalTaskClient();
    const { taskId } = await client.createApprovalTask(makePayload());

    client.approveTask(taskId, "supervisor-001", "Looks good");

    const result = await client.getApprovalResult(taskId);
    expect(result.status).toBe("approved");
    if (result.status === "approved") {
      expect(result.decidedBy).toBe("supervisor-001");
      expect(result.reason).toBe("Looks good");
    }
  });

  // AP-04: Rejected result
  it("AP-04: returns rejected after setting rejection", async () => {
    const client = new InMemoryApprovalTaskClient();
    const { taskId } = await client.createApprovalTask(makePayload());

    client.rejectTask(taskId, "supervisor-001", "Not now");

    const result = await client.getApprovalResult(taskId);
    expect(result.status).toBe("rejected");
    if (result.status === "rejected") {
      expect(result.decidedBy).toBe("supervisor-001");
    }
  });

  // AP-05: Request replan
  it("AP-05: returns request_replan", async () => {
    const client = new InMemoryApprovalTaskClient();
    const { taskId } = await client.createApprovalTask(makePayload());

    client.requestReplan(taskId, "supervisor-001", "Try a different approach");

    const result = await client.getApprovalResult(taskId);
    expect(result.status).toBe("request_replan");
    if (result.status === "request_replan") {
      expect(result.reason).toBe("Try a different approach");
    }
  });

  // AP-06: Unknown taskId
  it("AP-06: returns pending for unknown taskId", async () => {
    const client = new InMemoryApprovalTaskClient();
    const result = await client.getApprovalResult("unknown-task-id");
    // Design doc says: "返回 pending 或明确 not_found，需文档固定"
    expect(result.status).toBe("pending");
  });

  // Payload is stored and retrievable
  it("stores and retrieves full payload for replay", async () => {
    const client = new InMemoryApprovalTaskClient();
    const payload = makePayload();
    const { taskId } = await client.createApprovalTask(payload);

    const stored = client.getPayload(taskId);
    expect(stored).toBeDefined();
    expect(stored!.agentRunId).toBe("run-001");
    expect(stored!.worldSnapshotHash).toBe("snap-abc");
    expect(stored!.taskGoalGraphRevision).toBe(5);
    expect(stored!.executorCatalogVersion).toBe("cat-v1");
    expect(stored!.agentContractHash).toBe("contract-abc");
  });

  // Cannot double-resolve
  it("throws when trying to resolve an already resolved task", async () => {
    const client = new InMemoryApprovalTaskClient();
    const { taskId } = await client.createApprovalTask(makePayload());

    client.approveTask(taskId);

    expect(() => client.rejectTask(taskId)).toThrow(/already resolved/);
  });

  // Sequential task IDs
  it("generates sequential unique task IDs", async () => {
    const client = new InMemoryApprovalTaskClient();
    const r1 = await client.createApprovalTask(makePayload());
    const r2 = await client.createApprovalTask(makePayload());
    const r3 = await client.createApprovalTask(makePayload());

    expect(r1.taskId).not.toBe(r2.taskId);
    expect(r2.taskId).not.toBe(r3.taskId);
    expect(r1.taskId).toContain("approval-0001");
    expect(r2.taskId).toContain("approval-0002");
    expect(r3.taskId).toContain("approval-0003");
  });
});
