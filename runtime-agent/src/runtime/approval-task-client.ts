import type { ApprovalTaskPayload } from "./permission-arbiter.js";

// ---------------------------------------------------------------------------
// Approval request / result types
// ---------------------------------------------------------------------------

export type ApprovalTaskCreated = {
  taskId: string;
  status: "created";
};

export type ApprovalResult =
  | { status: "pending" }
  | { status: "approved"; decidedBy: string; reason?: string }
  | { status: "rejected"; decidedBy: string; reason?: string }
  | { status: "redirect_to_supervisor"; decidedBy: string; reason?: string }
  | { status: "request_replan"; decidedBy: string; reason?: string };

// ---------------------------------------------------------------------------
// ApprovalTaskClient interface
// ---------------------------------------------------------------------------

export interface ApprovalTaskClient {
  createApprovalTask(payload: ApprovalTaskPayload): Promise<ApprovalTaskCreated>;
  getApprovalResult(taskId: string): Promise<ApprovalResult>;
  resolveApprovalTask?(
    taskId: string,
    decision: "approve" | "reject",
    decidedBy: string,
    reason?: string,
  ): Promise<ApprovalResult> | ApprovalResult;
}

// ---------------------------------------------------------------------------
// InMemoryApprovalTaskClient (for testing)
// ---------------------------------------------------------------------------

export class InMemoryApprovalTaskClient implements ApprovalTaskClient {
  #tasks: Map<string, { payload: ApprovalTaskPayload; result: ApprovalResult }> = new Map();
  #counter = 0;

  async createApprovalTask(payload: ApprovalTaskPayload): Promise<ApprovalTaskCreated> {
    const taskId = `approval-${String(++this.#counter).padStart(4, "0")}`;
    this.#tasks.set(taskId, { payload, result: { status: "pending" } });
    return { taskId, status: "created" };
  }

  async getApprovalResult(taskId: string): Promise<ApprovalResult> {
    const entry = this.#tasks.get(taskId);
    if (!entry) {
      return { status: "pending" }; // Unknown tasks treated as pending
    }
    return entry.result;
  }

  resolveApprovalTask(
    taskId: string,
    decision: "approve" | "reject",
    decidedBy: string,
    reason?: string,
  ): ApprovalResult {
    const result: ApprovalResult = decision === "approve"
      ? { status: "approved", decidedBy, reason }
      : { status: "rejected", decidedBy, reason };
    this.#setResult(taskId, result);
    return result;
  }

  // ---------------------------------------------------------------------------
  // Test helpers — set results programmatically
  // ---------------------------------------------------------------------------

  approveTask(taskId: string, decidedBy = "test-user", reason?: string): void {
    this.#setResult(taskId, { status: "approved", decidedBy, reason });
  }

  rejectTask(taskId: string, decidedBy = "test-user", reason?: string): void {
    this.#setResult(taskId, { status: "rejected", decidedBy, reason });
  }

  redirectTask(taskId: string, decidedBy = "test-user", reason?: string): void {
    this.#setResult(taskId, { status: "redirect_to_supervisor", decidedBy, reason });
  }

  requestReplan(taskId: string, decidedBy = "test-user", reason?: string): void {
    this.#setResult(taskId, { status: "request_replan", decidedBy, reason });
  }

  /** Get stored payload for a task */
  getPayload(taskId: string): ApprovalTaskPayload | undefined {
    return this.#tasks.get(taskId)?.payload;
  }

  // ---------------------------------------------------------------------------
  // Private
  // ---------------------------------------------------------------------------

  #setResult(taskId: string, result: ApprovalResult): void {
    const entry = this.#tasks.get(taskId);
    if (!entry) {
      throw new Error(`Approval task ${taskId} not found`);
    }
    // Only allow setting from pending
    if (entry.result.status !== "pending") {
      throw new Error(`Approval task ${taskId} already resolved as ${entry.result.status}`);
    }
    entry.result = result;
  }
}
