import { DecisionObservability, type ObservabilityState } from "./decision-observability.js";
import { ExecutionCoordinator, type ExecutionOptions, type ExecutionState } from "./execution-coordinator.js";
import type { MissionGoal } from "./mission-goal.js";
import { createHash, randomUUID } from "node:crypto";
import type { AgentContract } from "../agents/agent-contract.js";
import { AgentLoopRunner, type AgentLoopInput, type AgentLoopResult, type AgentLoopLlmProvider } from "../agents/agent-loop-runner.js";
import type { ExecutorCatalogResponse, ExecutorContract } from "../control-plane/agent-command.js";
import { guardFactionCommand } from "../control-plane/v1-dispatch-guard.js";
import type { RuntimeSnapshot } from "../schemas/runtime.js";
import { AgentOrchestrator } from "./agent-orchestrator.js";
import { InMemoryApprovalTaskClient } from "./approval-task-client.js";
import { ExecutorCatalogStore } from "./executor-catalog.js";
import { FactionError, FactionRegistry, type FactionRunScope } from "./faction-registry.js";
import { MissionGoalStore, predicateSchema, type MissionInput } from "./mission-goal.js";
import { PermissionArbiter } from "./permission-arbiter.js";
import { SessionJournal } from "./session-journal.js";
import { TaskGoalGraph } from "./task-goal-graph.js";
import { TaskGoalValidator } from "./task-goal-validator.js";
import { agentCommandFromDispatchPlan, compileTaskGoalDispatchPlan } from "./task-goal-dispatch.js";

export interface FactionSavedState {
  scope: FactionRunScope; running: boolean; tick: number; missions: MissionGoal[];
  graph: ReturnType<TaskGoalGraph["exportState"]>; updates: Array<[string, number]>;
  lastPlanning?: Array<[string, number]>;
  lastPlanningContexts?: Array<[string, string]>;
  nextPlanner?: Array<[string, number]>;
  journal?: ReturnType<SessionJournal["events"]>;
  observability?: ObservabilityState;
  windows: ReturnType<MissionGoalStore["evaluator"]["exportState"]>; execution?: ExecutionState;
}

/** A faction owns its graph, planner lifecycle, catalog, evidence and memory. */
export class FactionRuntime {
  readonly missions: MissionGoalStore;
  readonly graph = new TaskGoalGraph();
  readonly catalog = new ExecutorCatalogStore();
  readonly observability = new DecisionObservability();
  readonly journal = new SessionJournal(2000, (event) => { this.observability.journal(event); this.#persist(); });
  readonly orchestrator: AgentOrchestrator;
  readonly contracts: AgentContract[];
  execution?: ExecutionCoordinator;
  #persist: () => void = () => {};
  #view?: RuntimeSnapshot;
  #observedAtMs = 0;
  #tick = 0;
  #running = true;
  #updates = new Map<string, number>();
  #lastPlanning = new Map<string, number>();
  #lastPlanningContexts = new Map<string, string>();
  #nextPlanner = new Map<string, number>();
  #diagnostics: Array<{ code: string; message: string; missionGoalId?: string }> = [];

  constructor(readonly scope: FactionRunScope, private registry: FactionRegistry, contracts: AgentContract[], provider: AgentLoopLlmProvider) {
    this.contracts = contracts.map((agent) => {
      if (agent.factionId && agent.factionId !== scope.factionId) throw new FactionError("CROSS_FACTION_CONTROL_DENIED", `agent ${agent.agentId} faction mismatch`);
      return { ...structuredClone(agent), factionId: scope.factionId };
    });
    if (new Set(this.contracts.map((a) => a.agentId)).size !== this.contracts.length) throw new FactionError("INVALID_AGENT_CONTRACT", "duplicate agent ID");
    this.missions = new MissionGoalStore(scope);
    this.orchestrator = new AgentOrchestrator({
      contracts: this.contracts, catalog: this.catalog, graph: this.graph, journal: this.journal,
      arbiter: new PermissionArbiter(), validator: new TaskGoalValidator(this.catalog),
      approvalClient: new InMemoryApprovalTaskClient(), loopRunner: new AgentLoopRunner(provider, (request) => { this.observability.request(request); this.#persist(); }), mode: "shadow",
      beforeRun: (_agent, context) => {
        if (!this.#running || !context.missionGoal) return false;
        try { this.missions.reservePlanningRun(context.missionGoal.missionGoalId); this.#persist(); return true; }
        catch (error) { this.#recordError(error); return false; }
      },
      applyResult: (agent, result, input) => {
        const before = this.graph.snapshotMap();
        try {
          this.applyPlan(agent, result, input);
          this.observability.adoption(result.record.agentRunId, "adopted", "本批任务已通过校验并原子采纳", result.patches.map(p => ({ taskGoalId: p.taskGoalId, before: before.get(p.taskGoalId), after: this.graph.get(p.taskGoalId) })));
        } catch (error) {
          this.observability.adoption(result.record.agentRunId, "rejected", error instanceof Error ? error.message : String(error));
          this.#recordError(error, input.missionGoal?.missionGoalId);
        }
        this.#persist();
      },
    });
  }

  configure(persist: () => void, execution?: Omit<ExecutionOptions, "scope" | "registry" | "graph" | "catalog" | "missions" | "persist">) {
    this.#persist = persist;
    if (execution) this.execution = new ExecutionCoordinator({ ...execution, onTransition: event => {
      const agentId = this.graph.get(event.taskGoalId)?.ownerAgentId;
      this.observability.event({ ...event, agentId, type: "execution.transition" });
    }, scope: this.scope, registry: this.registry,
      graph: this.graph, catalog: this.catalog, missions: this.missions, persist });
  }
  exportState(): FactionSavedState { return { scope: this.scope, running: this.#running, tick: this.#tick, missions: this.missions.list(),
    observability: this.observability.exportState(), journal: this.journal.events().slice(-2000), graph: this.graph.exportState(), updates: [...this.#updates],
    lastPlanning: [...this.#lastPlanning], lastPlanningContexts: [...this.#lastPlanningContexts], nextPlanner: [...this.#nextPlanner], windows: this.missions.evaluator.exportState(), execution: this.execution?.exportState() }; }
  restore(state: FactionSavedState) {
    if (state.journal) this.journal.restore(state.journal);
    if (state.observability) this.observability.restore(state.observability);
    this.#tick = state.tick; this.graph.restore(state.graph); this.#updates = new Map(state.updates);
    this.#lastPlanning = new Map(state.lastPlanning ?? []);
    this.#lastPlanningContexts = new Map(state.lastPlanningContexts ?? []);
    this.#nextPlanner = new Map(state.nextPlanner ?? []);
    this.missions.restore(state.missions.map((m) => ({ ...m, scope: { ...this.scope } })));
    this.missions.evaluator.restore(state.windows);
    if (state.execution) this.execution?.restore(state.execution);
    if (!state.running) this.stop();
  }
  get running(): boolean { return this.#running; }
  stop(): void { this.observability.stopRuns(); this.#running = false; this.orchestrator.stop(); this.execution?.stopAdmission(); }
  waitForPlanning(): Promise<void> { return this.orchestrator.waitForIdle(); }

  refreshCatalog(catalog: ExecutorCatalogResponse, contracts: ExecutorContract[]): void {
    const byId = new Map(contracts.map((c) => [c.executorId, c]));
    const items = catalog.executors ?? catalog.nodes?.flatMap((n) => n.children) ?? [];
    const filtered = items.filter((item) => {
      const contract = byId.get(item.executorId);
      const id = contract?.agentId ?? contract?.agentInstanceId;
      return (!this.execution || contract?.runtimeSafe === true) && id && this.registry.owner(id) === this.scope.factionId &&
        (!item.agentId || item.agentId === id) && (Boolean(item.agentId) || !item.agentInstanceId || item.agentInstanceId === id);
    });
    this.catalog.loadFromAgentApi({
      catalog: { catalogVersion: createHash("sha256").update(JSON.stringify({ items: filtered, contracts: filtered.map((i) => byId.get(i.executorId)) })).digest("hex"),
        etag: "faction-local", view: "flat", executors: filtered },
      contracts: filtered.map((i) => byId.get(i.executorId)!), tickId: this.#tick,
    });
  }

  createMission(input: MissionInput) {
    if (!this.contracts.some(agent => agent.authorityLevel !== "human_required"))
      throw new FactionError("NO_PLANNING_AGENT", "bind an Agent Workspace to this faction before creating a mission");
    if (this.missions.list().length >= 100) throw new FactionError("PLANNING_BUDGET_EXHAUSTED", "maximum 100 missions per faction run");
    const mission = this.missions.create(input); this.#persist(); return mission;
  }
  reviseMission(id: string, expectedRevision: number, input: MissionInput) {
    const mission = this.missions.revise(id, expectedRevision, input);
    this.#cancelRemainingGoals(id, "mission criteria revised");
    this.#persist(); return mission;
  }
  cancelMission(id: string) {
    const mission = this.missions.cancel(id);
    this.#cancelRemainingGoals(id, "mission cancelled");
    this.#persist(); return mission;
  }
  reviewMission(id: string, input: import("./mission-goal.js").MissionReviewInput) {
    const mission = this.missions.review(id, input, this.#view ? { snapshotRef: this.#view.snapshotRef, observedAtMs: this.#observedAtMs } : undefined);
    this.#persist(); return mission;
  }
  activateMission(id: string) { const mission = this.missions.activate(id, this.#view?.simulationTime !== undefined); this.#persist(); return mission; }

  observe(view: RuntimeSnapshot, nowMs: number): void {
    this.#view = structuredClone(view);
    this.#observedAtMs = nowMs;
    this.#tick++;
    const evidence = { snapshot: this.#view, nowMs: Date.now(), observedAtMs: nowMs, simulationTime: view.simulationTime };
    this.execution?.observe(this.#view, nowMs, this.#tick);
    // Shadow mode never fabricates command ACKs or physical action completion.
    for (const goal of this.graph.list()) {
      if (goal.kind !== "milestone" || goal.state !== "validating") continue;
      const criterion = predicateSchema.safeParse(goal.successCriteria);
      if (!criterion.success) continue;
      const result = this.missions.evaluator.evaluate(criterion.data, evidence, `task/${goal.taskGoalId}`);
      if (result.result === "satisfied" && goal.decompositionStatus === "sealed" &&
        this.graph.list().filter((g) => g.parentTaskGoalId === goal.taskGoalId).every((g) => g.state === "succeeded") &&
        goal.dependsOn.every((id) => this.graph.get(id)?.state === "succeeded")) {
        this.graph.completeMilestone(goal.taskGoalId, this.#tick);
        this.journal.append({ type: "task_goal.state.changed", before: goal, after: this.graph.get(goal.taskGoalId)!, reason: "milestone criterion satisfied" });
      }
    }
    for (const mission of this.missions.list()) {
      const evaluated = this.missions.evaluate(mission.missionGoalId, evidence, this.execution?.hasInFlight(mission.missionGoalId) ?? false);
      if (["finalizing", "succeeded", "failed", "cancelled"].includes(evaluated.state)) this.#cancelRemainingGoals(mission.missionGoalId, `mission ${evaluated.state}`, evaluated.pendingOutcome !== "succeeded" && evaluated.state !== "succeeded");
    }
  }

  #cancelRemainingGoals(missionId: string, reason: string, cancelInFlight = true): void {
    if (cancelInFlight) this.execution?.cancelMission(missionId);
    for (const goal of this.graph.list()) {
      if (goal.parentGlobalGoalId !== missionId || ["succeeded", "cancelled"].includes(goal.state)) continue;
      if (this.execution?.list().some((i) => i.command.taskGoalId === goal.taskGoalId && !["completed", "failed", "cancelled"].includes(i.state))) continue;
      const result = this.graph.applyPatch({ tickId: this.#tick, patch: { op: "cancel", taskGoalId: goal.taskGoalId,
        expectedRevision: goal.revision, sourceAgentRunId: "mission-evaluator", reason } });
      if (result.ok) this.journal.append({ type: "task_goal.state.changed", before: goal, after: result.taskGoal, reason });
    }
  }

  plan(nowMs = Date.now()): void {
    if (!this.#running || !this.#view || nowMs - this.#observedAtMs > 5000) return;
    if (this.orchestrator.hasActiveRuns()) return;
    for (const mission of this.missions.list()) {
      if (mission.planningMode === "review_only" || (mission.planningMode === "automatic" && !mission.successCriteria) || mission.state !== "active") continue;
      if (mission.planningRuns >= mission.planningBudget.maxPlanningRuns) continue;
      const planningContext = mission.planningMode === "decompose" ? createHash("sha256").update(JSON.stringify({
        world: this.#view.snapshotHash,
        goals: this.graph.list().filter(goal => goal.parentGlobalGoalId === mission.missionGoalId).map(goal => [goal.taskGoalId, goal.revision, goal.state]),
      })).digest("hex") : "";
      const lastPlanning = this.#lastPlanning.get(mission.missionGoalId) ?? -Infinity;
      const contextChanged = planningContext !== this.#lastPlanningContexts.get(mission.missionGoalId);
      const intervalMs = mission.planningMode === "decompose" ? contextChanged ? 5_000 : 15_000 : 1000;
      if (nowMs - lastPlanning < intervalMs) continue;
      const rank = { supervisor: 0, coordinator: 1, frontline: 2, human_required: 3 };
      const planners = this.contracts.filter(agent => agent.authorityLevel !== "human_required")
        .sort((left, right) => rank[left.authorityLevel] - rank[right.authorityLevel]);
      if (!planners.length) continue;
      const plannerIndex = this.#nextPlanner.get(mission.missionGoalId) ?? 0;
      this.#lastPlanning.set(mission.missionGoalId, nowMs);
      this.#nextPlanner.set(mission.missionGoalId, (plannerIndex + 1) % planners.length);
      if (mission.planningMode === "decompose") this.#lastPlanningContexts.set(mission.missionGoalId, planningContext);
      this.#persist();
      const context = {
        tickId: this.#tick, worldSnapshotHash: this.#view.snapshotHash ?? "unknown", missionGoal: mission,
        worldStateSummary: { ...structuredClone(this.#view), executionFeedback: this.execution?.list().map((i) => ({ commandId: i.command.commandId, taskGoalId: i.command.taskGoalId, state: i.state, diagnostic: i.diagnostic })) ?? [], simTime: this.#view.simulationTime ?? null, simulationClockAvailable: this.#view.simulationTime !== undefined },
        recentEvents: this.#view.recentEvents,
      };
      this.orchestrator.onMissionPlanningTick(mission.missionGoalId, planners[plannerIndex % planners.length].agentId, context);
      break;
    }
  }

  applyPlan(agent: AgentContract, result: AgentLoopResult, input: AgentLoopInput): void {
    if (!this.#running || !this.#view || Date.now() - this.#observedAtMs > 5000 || !input.missionGoal) throw new FactionError("STALE_PLANNING_CONTEXT", "stopped or missing mission");
    const mission = this.missions.get(input.missionGoal.missionGoalId);
    if (mission.planningMode === "review_only" || (mission.planningMode === "automatic" && !mission.successCriteria) || mission.state !== "active" || mission.criterionRevision !== input.missionGoal.criterionRevision ||
      input.missionGoal.scope.controllerEpoch !== this.scope.controllerEpoch ||
      input.executorCatalogVersion !== this.catalog.version()) {
      throw new FactionError("STALE_PLANNING_CONTEXT", "mission, world, or catalog changed");
    }
    if (result.patches.filter((p) => p.op === "create").length > mission.planningBudget.maxNewGoalsPerRun) throw new FactionError("PLANNING_BUDGET_EXHAUSTED", "oversized patch batch");
    result = { ...result, patches: result.patches.map((p) => ({ ...p, sourceAgentRunId: result.record.agentRunId })) };
    const arbiter = new PermissionArbiter();
    const validator = new TaskGoalValidator(this.catalog);
    const before = this.graph.snapshotMap();
    this.graph.applyBatch({
      patches: result.patches, expectedRevision: input.taskGoalGraphRevision, tickId: this.#tick,
      scope: this.scope, missionGoalId: mission.missionGoalId,
      maxDepth: mission.planningBudget.maxDepth, maxActiveGoals: mission.planningBudget.maxActiveGoals,
      validate: (patch, candidate) => {
        if (patch.op === "update" && (this.#updates.get(patch.taskGoalId) ?? 0) >= mission.planningBudget.maxReplansPerGoal) throw new FactionError("PLANNING_BUDGET_EXHAUSTED", "goal revision budget exhausted");
        if (patch.op === "update" && this.execution?.list().some((i) => i.command.taskGoalId === patch.taskGoalId && !["completed", "failed", "cancelled"].includes(i.state))) {
          throw new FactionError("COMMAND_IN_FLIGHT", "an executing goal cannot change its contract or outcome criteria");
        }
        const goal = candidate.get(patch.taskGoalId)!;
        if (patch.op === "create" && (patch.ownerAgentId !== agent.agentId || patch.authorityLevel !== agent.authorityLevel)) {
          throw new FactionError("CROSS_FACTION_CONTROL_DENIED", "agent may only create its own goals with its bound authority");
        }
        const entry = this.catalog.get(goal.executorId);
        const permission = arbiter.evaluate(agent, patch, before.get(patch.taskGoalId), {
          agentRunId: result.record.agentRunId, worldSnapshotHash: input.worldSnapshotHash,
          taskGoalGraphRevision: input.taskGoalGraphRevision, executorCatalogVersion: input.executorCatalogVersion, catalogExecutor: entry,
        });
        if (permission.status !== "allowed") throw new FactionError("GOAL_PERMISSION_DENIED", permission.reason);
        if (patch.op === "cancel") return;
        if (goal.kind === "milestone") {
          if (Object.keys(goal.successCriteria).length > 0) this.missions.evaluator.validate(predicateSchema.parse(goal.successCriteria));
          else if (mission.planningMode !== "decompose") throw new FactionError("MISSION_CRITERIA_INCOMPLETE", "milestone requires a registered criterion");
        } else {
          if (!entry?.contract) throw new FactionError("EXECUTOR_CONTRACT_REQUIRED", goal.executorId);
          const paramValidation = this.catalog.validateExecutorParams(entry, goal.executorParams);
          if (!paramValidation.ok) throw new FactionError("TASK_GOAL_INVALID", paramValidation.errors.map((e) => e.message).join("; "));
          guardFactionCommand({ scope: this.scope, registry: this.registry, contract: entry.contract, view: this.#view!,
            expectedOwnershipRevision: this.registry.revision(), command: { commandId: "admission", executorId: entry.contract.executorId,
              agentId: entry.contract.agentId ?? entry.contract.agentInstanceId, params: goal.executorParams, dryRun: true } });
          const validation = validator.validatePatch(patch, candidate, { worldStateSummary: this.#view as unknown as Record<string, unknown> });
          if (!validation.ok) throw new FactionError("TASK_GOAL_INVALID", validation.errors.map((e) => e.message).join("; "));
          const plan = compileTaskGoalDispatchPlan({ catalogEntry: entry, taskGoal: goal, snapshot: this.#view });
          const command = agentCommandFromDispatchPlan(plan);
          guardFactionCommand({ scope: this.scope, registry: this.registry, command, contract: entry.contract, view: this.#view!, expectedOwnershipRevision: this.registry.revision() });
        }
      },
    });
    for (const patch of result.patches) if (patch.op === "update") {
      this.#updates.set(patch.taskGoalId, (this.#updates.get(patch.taskGoalId) ?? 0) + 1);
      const goal = this.graph.get(patch.taskGoalId)!;
      if (["replan_required", "blocked"].includes(goal.state)) {
        this.graph.markState({ taskGoalId: goal.taskGoalId, to: "replanning", tickId: this.#tick, reason: "accepted revised plan" });
        this.graph.markState({ taskGoalId: goal.taskGoalId, to: "validating", tickId: this.#tick, reason: "revalidate revised plan" });
      }
    }
    for (const patch of result.patches) this.journal.append({ type: "task_goal.state.changed", before: before.get(patch.taskGoalId), after: this.graph.get(patch.taskGoalId)!, reason: `faction plan ${result.record.agentRunId}` });
    this.#persist();
  }

  state() {
    const missions = this.missions.list();
    const planningReadiness = missions.map(mission => {
      const blockers: string[] = [];
      const generatedGoals = this.graph.list().filter(goal => goal.parentGlobalGoalId === mission.missionGoalId && goal.kind === "milestone" && !["cancelled", "succeeded"].includes(goal.state)).length;
      if (!this.#running) blockers.push("FACTION_STOPPED");
      if (mission.state !== "active") blockers.push("MISSION_NOT_ACTIVE");
      if (mission.planningMode === "review_only") blockers.push("REVIEW_ONLY");
      if (mission.planningMode === "automatic" && !mission.successCriteria) blockers.push("SUCCESS_CRITERIA_MISSING");
      if (mission.planningRuns >= mission.planningBudget.maxPlanningRuns) blockers.push("PLANNING_BUDGET_EXHAUSTED");
      if (!this.#view || Date.now() - this.#observedAtMs > 5000) blockers.push("WORLD_STATE_STALE");
      if (!this.contracts.some(agent => agent.authorityLevel !== "human_required" && (mission.planningMode !== "decompose" || agent.outputPolicy.includes("task_goal.create")))) blockers.push("NO_PLANNING_AGENT");
      return { missionGoalId: mission.missionGoalId, ready: blockers.length === 0, generatedGoals, blockers, planningRuns: mission.planningRuns,
        lastPlanningAtMs: this.#lastPlanning.get(mission.missionGoalId) ?? null };
    });
    return { scope: { ...this.scope }, status: this.#running ? "running" : "stopped", mode: this.execution ? "active" : "shadow", commands: this.execution?.list() ?? [],
      tickId: this.#tick, missions, planningReadiness, goals: structuredClone(this.graph.list()), graphRevision: this.graph.revision(),
      executors: structuredClone(this.catalog.all()), snapshot: this.#view ? structuredClone(this.#view) : null,
      agents: this.contracts.map(a => ({ agentId: a.agentId, displayName: a.displayName ?? a.agentId, authorityLevel: a.authorityLevel, missionScope: a.missionScope, sourceFile: a.sourceFile, sourceHash: a.sourceHash })),
      planningEvents: structuredClone(this.journal.events().slice(-100)),
      diagnostics: structuredClone(this.#diagnostics) };
  }

  #recordError(error: unknown, missionGoalId?: string): void {
    this.#diagnostics.push({ code: error instanceof FactionError ? error.code : "PLANNING_FAILED", message: error instanceof Error ? error.message : String(error), missionGoalId });
    this.#diagnostics = this.#diagnostics.slice(-100);
  }
}

export function newFactionScope(recordSig: string, battleRunId: string, factionId: string, controllerEpoch: number): FactionRunScope {
  return { recordSig, battleRunId, factionId, runtimeSessionId: randomUUID(), controllerEpoch };
}
