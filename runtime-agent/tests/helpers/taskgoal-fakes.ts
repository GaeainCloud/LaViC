import type { AgentContract } from "../../src/agents/agent-contract.js";
import type { AgentRunRecord } from "../../src/agents/agent-run-record.js";
import type { AgentLoopLlmProvider } from "../../src/agents/agent-loop-runner.js";
import type {
  TaskGoal,
  TaskGoalPatch,
} from "../../src/runtime/task-goal-types.js";
import type {
  ExecutorCatalogEntry,
} from "../../src/runtime/executor-catalog.js";
import type {
  RuntimeSnapshot,
} from "../../src/schemas/runtime.js";
import { InMemoryApprovalTaskClient } from "../../src/runtime/approval-task-client.js";

// ---------------------------------------------------------------------------
// Fake LLM provider
// ---------------------------------------------------------------------------

export class FakeAgentLoopLlmProvider implements AgentLoopLlmProvider {
  private responses: Array<{ raw: string }> = [];
  prompts: string[] = [];
  jsonSchemas: Array<Record<string, unknown>> = [];
  contexts: Array<Parameters<AgentLoopLlmProvider["generate"]>[2]> = [];

  /** Set pre-determined responses to return in order */
  setResponses(responses: Array<{ raw: string }>): void {
    this.responses = [...responses];
  }

  /** Set a single response to return */
  setResponse(raw: string): void {
    this.responses = [{ raw }];
  }

  async generate(
    jsonSchema: Record<string, unknown>,
    prompt: string,
    context?: Parameters<AgentLoopLlmProvider["generate"]>[2],
  ): Promise<{ raw: string }> {
    this.jsonSchemas.push(jsonSchema);
    this.prompts.push(prompt);
    this.contexts.push(context);
    if (this.responses.length === 0) {
      throw new Error("No fake responses configured");
    }
    return this.responses.shift()!;
  }

  /** Build a valid JSON response with patches */
  static validPatchesResponse(patches: TaskGoalPatch[] = []): string {
    return JSON.stringify({ patches, notes: ["reasoning"] });
  }

  /** Non-JSON response */
  static nonJsonResponse = "This is not JSON";

  /** Schema-invalid JSON response */
  static schemaInvalidResponse = JSON.stringify({ patches: [{ invalid: true }] });

  /** Empty patches JSON */
  static emptyPatchesResponse = JSON.stringify({ patches: [], notes: ["nothing to do"] });
}

// ---------------------------------------------------------------------------
// Factory functions
// ---------------------------------------------------------------------------

export function createAgentContract(
  overrides: Partial<AgentContract> = {},
): AgentContract {
  return {
    agentId: overrides.agentId ?? "test-agent",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    group: overrides.group ?? "group-alpha",
    missionScope: overrides.missionScope ?? ["test"],
    inputPolicy: overrides.inputPolicy ?? {
      worldState: [],
      events: [],
      taskGoals: "own",
      executorCatalog: [],
      memory: "session",
    },
    outputPolicy: overrides.outputPolicy ?? ["task_goal.create", "task_goal.update", "task_goal.cancel"],
    canUpdate: overrides.canUpdate ?? { ownTaskGoals: true, groupTaskGoals: false, allTaskGoals: false },
    requiresReviewFor: overrides.requiresReviewFor ?? [],
    failureStrategy: overrides.failureStrategy ?? ["replan", "escalate"],
    memoryScope: overrides.memoryScope ?? "session",
    sourceFile: overrides.sourceFile ?? "/fake/agent.md",
    sourceHash: overrides.sourceHash ?? "abc123",
    promptBody: overrides.promptBody ?? "You are a test agent.",
  } as AgentContract;
}

// eslint-disable-next-line @typescript-eslint/no-explicit-any
export function createTaskGoal(overrides: Record<string, any> = {}): TaskGoal {
  return {
    taskGoalId: overrides.taskGoalId ?? "tg-001",
    parentGlobalGoalId: overrides.parentGlobalGoalId ?? "global-001",
    kind: overrides.kind,
    parentTaskGoalId: overrides.parentTaskGoalId,
    coordinationGroupId: overrides.coordinationGroupId,
    executionMode: overrides.executionMode,
    maxConcurrency: overrides.maxConcurrency,
    completionPolicy: overrides.completionPolicy,
    supersedesTaskGoalId: overrides.supersedesTaskGoalId,
    attemptNo: overrides.attemptNo,
    physicalAttemptNo: overrides.physicalAttemptNo,
    contribution: overrides.contribution,
    decompositionStatus: overrides.decompositionStatus,
    ownerAgentId: overrides.ownerAgentId ?? "agent-001",
    group: overrides.group ?? "group-alpha",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    state: overrides.state ?? "validating",
    objective: overrides.objective ?? "Test objective",
    executorId: overrides.executorId ?? "exec-001",
    executorParams: overrides.executorParams ?? {},
    preconditions: overrides.preconditions ?? {},
    successCriteria: overrides.successCriteria ?? {},
    dependsOn: overrides.dependsOn ?? [],
    priority: overrides.priority ?? 50,
    trigger: overrides.trigger ?? { type: "immediate" },
    createdAtTick: overrides.createdAtTick ?? 1,
    updatedAtTick: overrides.updatedAtTick ?? 1,
    lastAttemptTick: overrides.lastAttemptTick,
    failureReason: overrides.failureReason,
    escalationTaskId: overrides.escalationTaskId,
    sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
    revision: overrides.revision ?? 0,
  };
}

// eslint-disable-next-line @typescript-eslint/no-explicit-any
export function createTaskGoalPatch(op: "create" | "update" | "cancel", overrides: Record<string, any> = {}): TaskGoalPatch {
  if (op === "cancel") {
    return {
      op: "cancel",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test cancel",
    };
  }
  if (op === "update") {
    return {
      op: "update",
      taskGoalId: overrides.taskGoalId ?? "tg-001",
      expectedRevision: overrides.expectedRevision ?? 0,
      changes: overrides.changes ?? { priority: 60 },
      sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
      reason: overrides.reason ?? "Test update",
    } as TaskGoalPatch;
  }
  return {
    op: "create",
    taskGoalId: overrides.taskGoalId ?? "tg-001",
    parentGlobalGoalId: overrides.parentGlobalGoalId ?? "global-001",
    kind: overrides.kind,
    parentTaskGoalId: overrides.parentTaskGoalId,
    coordinationGroupId: overrides.coordinationGroupId,
    executionMode: overrides.executionMode,
    maxConcurrency: overrides.maxConcurrency,
    completionPolicy: overrides.completionPolicy,
    supersedesTaskGoalId: overrides.supersedesTaskGoalId,
    attemptNo: overrides.attemptNo,
    physicalAttemptNo: overrides.physicalAttemptNo,
    contribution: overrides.contribution,
    decompositionStatus: overrides.decompositionStatus,
    ownerAgentId: overrides.ownerAgentId ?? "agent-001",
    group: overrides.group ?? "group-alpha",
    authorityLevel: overrides.authorityLevel ?? "frontline",
    objective: overrides.objective ?? "Test objective",
    executorId: overrides.executorId ?? "exec-001",
    executorParams: overrides.executorParams ?? {},
    preconditions: overrides.preconditions ?? {},
    successCriteria: overrides.successCriteria ?? {},
    dependsOn: overrides.dependsOn ?? [],
    priority: overrides.priority ?? 50,
    trigger: overrides.trigger ?? { type: "immediate" },
    sourceAgentRunId: overrides.sourceAgentRunId ?? "run-001",
    reason: overrides.reason ?? "Test create",
  } as TaskGoalPatch;
}

export function createExecutorCatalogEntry(
  overrides: Partial<ExecutorCatalogEntry> = {},
): ExecutorCatalogEntry {
  return {
    executorId: overrides.executorId ?? "exec-001",
    commandExecutorId: overrides.commandExecutorId,
    engineAction: overrides.engineAction ?? "POINT_FLY",
    contractId: overrides.contractId,
    contractRef: overrides.contractRef,
    contractDigest: overrides.contractDigest,
    invocationKind: overrides.invocationKind,
    name: overrides.name,
    agentId: overrides.agentId,
    agentInstanceId: overrides.agentInstanceId,
    agentName: overrides.agentName,
    agentNameI18n: overrides.agentNameI18n,
    agentType: overrides.agentType,
    availabilityReason: overrides.availabilityReason,
    description: overrides.description ?? "Test executor",
    instanceSelector: overrides.instanceSelector ?? {},
    paramSchema: overrides.paramSchema ?? {},
    availability: overrides.availability ?? "available",
    riskLevel: overrides.riskLevel ?? "low",
    resourceBindingPolicy: overrides.resourceBindingPolicy ?? "executor_instance",
    contract: overrides.contract,
    catalogSource: overrides.catalogSource,
    catalogEtag: overrides.catalogEtag,
    cliSchemaVersion: overrides.cliSchemaVersion ?? "1.0.0",
    catalogVersion: overrides.catalogVersion ?? "v1",
    updatedAtTick: overrides.updatedAtTick ?? 0,
  };
}

export function createRuntimeSnapshot(
  overrides: Partial<RuntimeSnapshot> = {},
): RuntimeSnapshot {
  return {
    recordSig: overrides.recordSig ?? "sig-001",
    sessionId: overrides.sessionId ?? "session-001",
    schemaVersion: overrides.schemaVersion ?? "v1",
    snapshotRef: overrides.snapshotRef,
    tickTime: overrides.tickTime ?? 0,
    simTime: overrides.simTime ?? 0,
    stepFreq: overrides.stepFreq ?? 0,
    platforms: overrides.platforms ?? [],
    tracks: overrides.tracks ?? [],
    targets: overrides.targets ?? [],
    formations: overrides.formations ?? [],
    resourceState: overrides.resourceState ?? [],
    recentEvents: overrides.recentEvents ?? [],
    commandAcks: overrides.commandAcks ?? [],
    health: overrides.health ?? { gaeactor: "unknown" },
  } as RuntimeSnapshot;
}

export { InMemoryApprovalTaskClient };
