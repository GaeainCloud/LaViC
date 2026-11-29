import { randomUUID, createHash } from "node:crypto";
import type { ControlPlaneGateway } from "../control-plane/client.js";
import { agentCommandStatusSchema, type AgentCommand, type AgentCommandStatus, type ExecutorContract } from "../control-plane/agent-command.js";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { guardFactionCommand } from "../control-plane/v1-dispatch-guard.js";
import { CommandLedger, feedbackKind, isPhysicalLaunchAction, type EngineFeedback } from "./command-ledger.js";
import { ResourceLockManager } from "./resource-lock-manager.js";
import { PlatformOutcomeEvaluator } from "./platform-outcome-evaluator.js";
import { agentCommandFromDispatchPlan, compileTaskGoalDispatchPlan, taskGoalWithEffectiveSuccessCriteria } from "./task-goal-dispatch.js";
import { FactionError, type FactionRegistry, type FactionRunScope } from "./faction-registry.js";
import type { ExecutorCatalogStore } from "./executor-catalog.js";
import type { TaskGoalGraph } from "./task-goal-graph.js";
import type { TaskGoal, TaskGoalState } from "./task-goal-types.js";
import { predicateSchema, type MissionGoalStore } from "./mission-goal.js";

export interface Invocation {
  agentRunId?: string;
  command: AgentCommand; contract: ExecutorContract; missionGoalId: string; criterionRevision: number;
  state: "reserved" | "submitting" | "delivery_unknown" | "accepted" | "completed" | "failed" | "cancelled";
  resourceIds: string[]; createdAt: number; updatedAt: number; feedback: EngineFeedback[];
  cancelRequested?: boolean; engineStatus?: AgentCommandStatus; diagnostic?: string;
}
export interface ExecutionState { invocations: Invocation[]; ledger: ReturnType<CommandLedger["list"]>; }
export interface ExecutionOptions {
  scope: FactionRunScope; registry: FactionRegistry; graph: TaskGoalGraph; catalog: ExecutorCatalogStore;
  missions: MissionGoalStore; gateway: ControlPlaneGateway; locks: ResourceLockManager;
  onTransition?: (event: { agentRunId?: string; taskGoalId: string; commandId?: string; reason: string }) => void;
  credential: () => string; persist: () => void; live: () => boolean; valid?: () => boolean;
}
const finished = (i: Invocation) => ["completed", "failed", "cancelled"].includes(i.state);

/** The only active faction dispatch path. An intent and resource reservation
 * commit together before any network write; transport failure never frees them. */
export class ExecutionCoordinator {
  readonly ledger = new CommandLedger();
  #invocations = new Map<string, Invocation>();
  #jobs = new Map<string, Promise<void>>();
  #snapshot?: RuntimeSnapshot;
  #observedAt = 0;
  #tick = 0;
  #accepting = true;
  #recovered = false;
  #roundRobin = 0;
  readonly #outcomes = new PlatformOutcomeEvaluator();
  constructor(private options: ExecutionOptions) {}
  exportState(): ExecutionState { return structuredClone({ invocations: [...this.#invocations.values()], ledger: this.ledger.list() }); }
  restore(state: ExecutionState) {
    this.ledger.restore(state.ledger); this.#invocations = new Map(structuredClone(state.invocations).map((i) => [i.command.commandId, i]));
    for (const i of this.#invocations.values()) if (!finished(i)) {
      i.state = "delivery_unknown"; i.diagnostic = "recovery requires engine reconciliation";
    }
    this.#recovered = true;
  }
  list() { return this.exportState().invocations; }
  hasInFlight(missionId?: string) { return [...this.#invocations.values()].some((i) => !finished(i) && (!missionId || i.missionGoalId === missionId)); }
  abandonTerminatedEngineRun() {
    for (const invocation of this.#invocations.values()) if (!finished(invocation)) this.#finish(invocation, "cancelled", "previous engine run terminated; invocation will never be replayed");
  }
  stopAdmission() { this.#accepting = false; }
  cancelMission(id: string) {
    for (const i of this.#invocations.values()) if (i.missionGoalId === id && !finished(i)) {
      i.cancelRequested = true; i.diagnostic = "engine cancellation unsupported; waiting for terminal outcome";
    }
    this.options.persist();
  }
  observe(snapshot: RuntimeSnapshot, observedAt: number, tick: number) { this.#snapshot = snapshot; this.#observedAt = observedAt; this.#tick = tick; }
  async idle() { await Promise.allSettled([...this.#jobs.values()]); }
  pump() {
    if (!this.#snapshot || this.options.valid?.() === false) return;
    // Reconciliation keeps running while admission is stopped/finalizing.
    const outstanding = [...this.#invocations.values()].filter((i) => !finished(i));
    const rotation = outstanding.length ? this.#roundRobin++ % outstanding.length : 0;
    for (const i of [...outstanding.slice(rotation), ...outstanding.slice(0, rotation)]) {
      if (!finished(i) && !this.#jobs.has(i.command.commandId) && this.#jobs.size < 3) this.#launch(i.command.commandId, () => this.#reconcile(i));
    }
    if (!this.#accepting || !this.options.live() || Date.now() - this.#observedAt > 5000) return;
    if (this.#recovered) {
      if (this.hasInFlight()) return;
      this.#recovered = false;
    }
    for (const goal of this.options.graph.list().sort((a, b) => b.priority - a.priority)) {
      if (this.#jobs.size >= 4) break;
      if (goal.kind === "milestone" || !["validating", "validated"].includes(goal.state)) continue;
      const mission = this.options.missions.get(goal.parentGlobalGoalId);
      if (mission.state !== "active" || goal.dependsOn.some((id) => this.options.graph.get(id)?.state !== "succeeded")) continue;
      if ([...this.#invocations.values()].some((i) => i.command.taskGoalId === goal.taskGoalId && !finished(i))) continue;
      try { this.#reserve(goal, mission.criterionRevision); }
      catch (error) {
        this.#move(goal.taskGoalId, "blocked", error instanceof Error ? error.message : String(error));
        this.options.persist();
      }
    }
  }
  #reserve(goal: TaskGoal, criterionRevision: number) {
    const { catalog, scope, registry, locks } = this.options;
    const entry = catalog.get(goal.executorId);
    if (!entry?.contract?.runtimeSafe || entry.availability !== "available") throw new FactionError("EXECUTOR_SCOPE_UNVERIFIED", goal.executorId);
    if (entry.contract.requiresApproval || entry.riskLevel === "high") throw new FactionError("APPROVAL_REQUIRED", "active executor requires a reviewed contract");
    const plan = compileTaskGoalDispatchPlan({ catalogEntry: entry, taskGoal: goal, snapshot: this.#snapshot });
    const invocationId = randomUUID();
    const command = agentCommandFromDispatchPlan(plan);
    command.commandId = `cmd_${createHash("sha256").update(JSON.stringify([scope.battleRunId, scope.factionId, goal.taskGoalId, goal.revision, invocationId])).digest("hex")}`;
    // Persist one correlation ID with the intent. Reconciliation and
    // retire-if-absent must recreate byte-equivalent native command identity.
    command.traceId = randomUUID();
    command.runtimeContext = { ...scope, missionGoalId: goal.parentGlobalGoalId, taskGoalId: goal.taskGoalId, taskGoalRevision: goal.revision,
      invocationId, ownershipRevision: registry.revision(), expectedEntityRevisions: Object.fromEntries(this.#snapshot!.platforms.filter((p) => p.agentId === command.agentId && typeof p.entityRevision === "string").map((p) => [String(p.agentId), String(p.entityRevision)])), validUntilWallTime: new Date(Date.now() + 15000).toISOString() };
    const controlled = guardFactionCommand({ scope, registry, command, contract: entry.contract, view: this.#snapshot!, expectedOwnershipRevision: registry.revision() });
    const resourceIds = controlled
      .map((id) => JSON.stringify([scope.battleRunId, id.replace(/^agent:/, ""), "control"]));
    const reserved = locks.acquire({ commandId: command.commandId, taskGoalId: goal.taskGoalId, resourceIds, tickId: this.#tick });
    if (!reserved.ok) return; // keep eligible; no busy spin and no new invocation persisted
    const intent: Invocation = { agentRunId: goal.sourceAgentRunId, command, contract: structuredClone(entry.contract), missionGoalId: goal.parentGlobalGoalId, criterionRevision,
      state: "reserved", resourceIds, createdAt: Date.now(), updatedAt: Date.now(), feedback: [] };
    this.#invocations.set(command.commandId, intent);
    const ledgerPlan = { ...plan, semanticKey: invocationId };
    this.ledger.createPlanned({ commandId: command.commandId, plan: ledgerPlan, tickId: this.#tick });
    this.ledger.recordResourcesLocked(command.commandId, resourceIds, this.#tick);
    this.#move(goal.taskGoalId, "validated", "contract and faction admitted");
    this.#move(goal.taskGoalId, "dispatch_planned", "durable intent created");
    this.#move(goal.taskGoalId, "ready_to_dispatch", "resources reserved");
    this.options.persist();
    this.#launch(command.commandId, async () => {
      if (!this.#accepting || !this.options.live() || this.options.missions.get(intent.missionGoalId).state !== "active") {
        this.#finish(intent, "cancelled", "admission closed before submit"); return;
      }
      guardFactionCommand({ scope, registry, command, contract: intent.contract, view: this.#snapshot!, expectedOwnershipRevision: command.runtimeContext!.ownershipRevision });
      intent.state = "submitting"; this.ledger.recordDispatchAttempt(command.commandId, this.#tick);
      this.#move(goal.taskGoalId, "waiting_engine_ack", "submitting persisted invocation");
      this.options.persist();
      try {
        const status = await this.options.gateway.submitAgentCommand!(command, this.options.credential());
        await this.#applyStatus(intent, status);
      } catch (error) {
        intent.state = "delivery_unknown"; intent.updatedAt = Date.now(); intent.diagnostic = `delivery unknown: ${error instanceof Error ? error.message : error}`;
        this.ledger.recordDeliveryUnknown(command.commandId, this.#tick);
        this.options.onTransition?.({ agentRunId: intent.agentRunId, taskGoalId: goal.taskGoalId, commandId: command.commandId, reason: "发送结果未知；保留资源并查询引擎" });
        this.options.persist();
      }
    });
  }
  #launch(id: string, work: () => Promise<void>) {
    const job = Promise.resolve().then(work).catch((error) => {
      const i = this.#invocations.get(id); if (i) i.diagnostic = error instanceof Error ? error.message : String(error);
      // Persistence failure leaves the last committed intent available for recovery.
    }).finally(() => { this.#jobs.delete(id); });
    this.#jobs.set(id, job);
  }
  async #reconcile(i: Invocation) {
    if (Date.now() - i.updatedAt < 250) return;
    const status = await this.options.gateway.getAgentCommandStatus!(i.command.commandId, this.options.credential());
    if (this.options.valid?.() === false) return;
    i.updatedAt = Date.now();
    const missing = status.errors.some((e) => ["command_not_found", "not_found"].includes(String(e.code)));
    if (missing) {
      // Absence alone is not proof: an old HTTP request might still be queued.
      // Serialize a durable rejection tombstone against engine admission first.
      const result = await this.options.gateway.runtimeControl!({ op: "retire_if_absent", battleRunId: this.options.scope.battleRunId, command: i.command }, this.options.credential());
      if (this.options.valid?.() === false) return;
      if (result.retired === true) this.#finish(i, "failed", "engine durably retired invocation before acceptance");
      else await this.#applyStatus(i, agentCommandStatusSchema.parse(result.status));
      return;
    }
    await this.#applyStatus(i, status);
  }
  async #applyStatus(i: Invocation, status: AgentCommandStatus) {
    if (this.options.valid?.() === false) return;
    if (status.commandId !== i.command.commandId) throw new FactionError("COMMAND_SCOPE_MISMATCH", "unexpected command response");
    i.engineStatus = status; i.updatedAt = Date.now();
    if (["rejected", "failed", "cancelled"].includes(status.state)) { this.#finish(i, status.state === "cancelled" ? "cancelled" : "failed", status.message ?? status.state); return; }
    if (!status.accepted || status.state === "timeout") {
      i.state = "delivery_unknown"; i.diagnostic = "engine outcome unresolved; resource remains reserved"; this.options.persist(); return;
    }
    i.state = "accepted";
    if (!this.ledger.get(i.command.commandId)?.ack) this.ledger.recordAck(i.command.commandId, { status: "accepted", rawStatus: status.state }, this.#tick);
    if (this.options.gateway.getAgentCommandEvents) {
      const events = await this.options.gateway.getAgentCommandEvents(i.command.commandId, this.options.credential());
      if (this.options.valid?.() === false) return;
      for (const e of events) {
        if (e.commandId !== i.command.commandId) continue;
        const id = createHash("sha256").update(JSON.stringify(e)).digest("hex");
        if (i.feedback.some((f) => f.feedbackId === id)) continue;
        const feedback = { feedbackId: id, commandId: e.commandId, type: e.state, payload: e, receivedAtTick: this.#tick };
        i.feedback.push(feedback);
        this.ledger.attachFeedback(i.command.commandId, feedback, this.#tick);
        if (e.state === "launch_started" || String(e.evidence?.kind ?? "").toLowerCase() === "launch_started") {
          this.ledger.recordLaunchConfirmation(i.command.commandId, e.evidence ?? e, this.#tick);
        }
      }
    }
    const launchRequired = isPhysicalLaunchAction(i.contract.actionKeyword);
    const ledgerEntry = this.ledger.get(i.command.commandId);
    const launchConfirmed = ledgerEntry?.launchConfirmedAtTick !== undefined;
    const projectileTerminal = ledgerEntry?.projectileTerminalAtTick !== undefined ||
      i.feedback.some((feedback) => feedbackKind(feedback) === "projectile_terminal");
    this.#move(
      i.command.taskGoalId!,
      launchRequired && !launchConfirmed
        ? "waiting_launch_confirmation"
        : launchRequired && !projectileTerminal
          ? "waiting_projectile_outcome"
          : "waiting_engine_feedback",
      launchRequired && !launchConfirmed
        ? "engine accepted; waiting for authoritative launch confirmation"
        : launchRequired && !projectileTerminal
          ? "physical launch confirmed; projectile is in flight"
          : "projectile terminal received; effect not yet verified",
    );
    if ((status.state === "succeeded" || launchConfirmed) && this.#snapshot && Date.now() - this.#observedAt <= 5000) {
      const goal = this.options.graph.get(i.command.taskGoalId!)!;
      const entry = this.options.catalog.get(goal.executorId);
      if (!entry) { i.diagnostic = "executor disappeared; completion needs review"; this.options.persist(); return; }
      // Contract criteria cannot be weakened by the model. Evaluate them first,
      // then any additional structured business condition from the TaskGoal.
      const requiredGoal = taskGoalWithEffectiveSuccessCriteria(entry, { ...goal, successCriteria: structuredClone(i.contract.successCriteria) });
      const outcome = this.#outcomes.evaluate({ taskGoal: requiredGoal, command: this.ledger.get(i.command.commandId)!, feedback: i.feedback, snapshot: this.#snapshot, tickId: this.#tick });
      const extra = predicateSchema.safeParse(goal.successCriteria);
      const business = extra.success ? this.options.missions.evaluator.evaluate(extra.data, { snapshot: this.#snapshot, nowMs: Date.now(), observedAtMs: this.#observedAt,
        simulationTime: this.#snapshot.simulationTime }, `action/${goal.taskGoalId}`) : undefined;
      const legacyExtra = !extra.success && Object.keys(goal.successCriteria).length ? this.#outcomes.evaluate({ taskGoal: goal, command: this.ledger.get(i.command.commandId)!, feedback: i.feedback, snapshot: this.#snapshot, tickId: this.#tick }) : undefined;
      if (outcome.result === "succeeded" && (!business || business.result === "satisfied") && (!legacyExtra || legacyExtra.result === "succeeded")) {
        await this.options.gateway.runtimeControl!({ op: "settle", battleRunId: this.options.scope.battleRunId,
          factionId: this.options.scope.factionId, controllerEpoch: this.options.scope.controllerEpoch,
          commandId: i.command.commandId }, this.options.credential());
        if (this.options.valid?.() === false) return;
        this.ledger.recordOutcome(i.command.commandId, outcome); this.#finish(i, i.cancelRequested ? "cancelled" : "completed", outcome.reason); return;
      }
      if (outcome.result === "failed" || outcome.result === "replan_required") {
        // The physical command reached an authoritative engine terminal state
        // even though the TaskGoal effect did not. Settle the engine reservation
        // before releasing the runtime lock and allowing replanning.
        if (status.state === "succeeded") {
          await this.options.gateway.runtimeControl!({ op: "settle", battleRunId: this.options.scope.battleRunId,
            factionId: this.options.scope.factionId, controllerEpoch: this.options.scope.controllerEpoch,
            commandId: i.command.commandId }, this.options.credential());
          if (this.options.valid?.() === false) return;
        }
        this.ledger.recordOutcome(i.command.commandId, outcome);
        this.#finish(i, "failed", outcome.reason);
        return;
      }
      i.diagnostic = business?.reason ?? legacyExtra?.reason ?? outcome.reason;
    }
    this.options.persist();
  }
  #finish(i: Invocation, state: "completed" | "failed" | "cancelled", reason: string) {
    i.state = state; i.diagnostic = reason; i.updatedAt = Date.now();
    const id = i.command.taskGoalId!;
    if (state === "completed") {
      this.#move(id, "feedback_received", reason); this.#move(id, "outcome_evaluated", reason); this.#move(id, "succeeded", reason);
    } else if (state === "cancelled") {
      const goal = this.options.graph.get(id)!;
      this.options.graph.applyPatch({ tickId: this.#tick, patch: { op: "cancel", taskGoalId: id, expectedRevision: goal.revision, sourceAgentRunId: "execution-coordinator", reason } });
      this.ledger.cancel(i.command.commandId, this.#tick);
    } else {
      this.#move(id, "replan_required", reason);
      this.ledger.recordOutcome(i.command.commandId, { outcomeId: randomUUID(), taskGoalId: id, commandId: i.command.commandId, result: "failed", reason, evidenceRefs: i.feedback.map((e) => e.feedbackId), evaluatedAtTick: this.#tick });
    }
    this.options.locks.releaseByCommand(i.command.commandId, this.#tick, reason);
    this.options.persist();
  }
  #move(id: string, state: TaskGoalState, reason: string) {
    const goal = this.options.graph.get(id); if (!goal || goal.state === state) return;
    // Outcomes/reconciliation may arrive after the goal has already reached a
    // later state. Never resurrect a terminal goal.
    if (["succeeded", "cancelled"].includes(goal.state)) return;
    const result = this.options.graph.markState({ taskGoalId: id, to: state, tickId: this.#tick, reason });
    if (result.ok) {
      const invocation = [...this.#invocations.values()].filter(i => i.command.taskGoalId === id).at(-1);
      this.options.onTransition?.({ agentRunId: invocation?.agentRunId, taskGoalId: id, commandId: invocation?.command.commandId, reason: `${state}: ${reason}` });
    }
    if (!result.ok && !["validated", "waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_engine_feedback"].includes(state)) throw new FactionError("EXECUTION_STATE_CONFLICT", result.reason);
  }
}
