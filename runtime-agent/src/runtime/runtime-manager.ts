import type { ModelRequestRecord } from "../llm/request-telemetry.js";
import { assertV1Mode, resolveV1Config } from "../control-plane/v1-config.js";
import { createHash } from "node:crypto";
import type { Dirent } from "node:fs";
import { readdir, readFile as readFileFS, writeFile } from "node:fs/promises";
import path from "node:path";

import JSON5 from "json5";
import pino from "pino";

import { AgentExecutor } from "../agents/executor.js";
import { AgentLoopRunner, type AgentLoopLlmProvider } from "../agents/agent-loop-runner.js";
import { loadAgentContracts } from "../agents/agent-md-loader.js";
import { InMemoryAgentPool } from "../agents/lifecycle.js";
import { RuntimeAuditLogger } from "../audit/runtime-audit.js";
import { ControlPlaneClient, type ControlPlaneGateway } from "../control-plane/client.js";
import { LegacyV1ControlPlane } from "../control-plane/legacy-v1.js";
import { discoverV1ControlPlaneFromProc } from "../control-plane/v1-discovery.js";
import type {
  BatchDispatchRequest,
  BatchDispatchResponse,
  LoadedScenario,
  Proposal,
  RuntimeAgentConfig,
  ReviewDecision,
  RuntimeEvent,
  RuntimeSnapshot,
} from "../schemas/runtime.js";
import {
  createLlmProvider,
  OpenAiCompatibleLlmProvider,
  writeLlmDebugEntry,
  type LlmProvider,
  type TodoPromptMessage,
} from "../llm/provider.js";
import { LlmGateway } from "../llm/gateway.js";
import {
  buildManualPromptEnvelope,
  outputSchemaHintForStage,
} from "../prompt/prompt-envelope-builder.js";
import { splitTaskGoalPromptForCache } from "../prompt/task-goal-prompt-splitter.js";
import { loadScenarioWorkspace } from "../workspace/loader.js";
import { InMemoryBlackboard } from "./blackboard.js";
import { CommandGate } from "./command-gate.js";
import type { DecisionContext, DecisionStrategy } from "./decision-strategy.js";
import { decideLane, type RuntimeLlmPolicy } from "./decision-lane-policy.js";
import { isFailedOrRejectedAck } from "../context/snapshot-reducer.js";
import { InMemoryMessageBus } from "./message-bus.js";
import {
  createDefaultFastExecutorRegistry,
  HybridAccelerationStrategy,
} from "./strategies/hybrid-acceleration-strategy.js";
import { createDefaultDecisionPluginRegistry } from "./plugins/air-strike-fast-plugin.js";
import { StagedPipelineStrategy } from "./strategies/staged-pipeline-strategy.js";
import { TickScheduler } from "./tick-scheduler.js";
import { FactStore } from "../blackboard/store.js";
import { PlanReducer, createInitialPlan } from "../blackboard/plan-reducer.js";
import { SimulationDetector } from "./simulation-detector.js";
import { appendTickHistory, TickFinalizer, type TickRecord } from "./tick-finalizer.js";
import { TodoScheduler, type TodoSchedulerSourceMode } from "./todo-scheduler.js";
import type {
  FastExecutor,
  FastExecutorOutput,
  FastExecutorRegistry,
  RuntimeActionBinding,
} from "./fast-executor.js";
import { createRuntimeActionExecutors } from "./executors/runtime-action-executor.js";
import {
  normalizeExecutorDisplay,
  type ExecutorDisplayModel,
} from "./executor-display.js";
import {
  buildOodaTrace,
  summarizeOodaTraceForLog,
  type OodaTraceRecord,
} from "./ooda-trace.js";
import {
  buildTaskGoalStageGateEvidenceState,
  buildTaskGoalWorldStateSummary,
  compactTaskGoalRecentEvents,
} from "./task-goal-context-view.js";
import { projectCurrentTargets } from "./current-target-view.js";
import { activeTodoStates, type TodoItem, type TodoState, type TodoSummary, type TodoTrigger } from "./todo-types.js";
import {
  buildTodoDisplayProjection,
  countTodoDisplayItems,
  type TodoDisplayModel,
  type TodoDisplayProjection,
} from "./todo-display.js";
import { InMemoryApprovalTaskClient } from "./approval-task-client.js";
import { TaskGoalRuntime } from "./runtime-manager-taskgoal.js";
import type { SessionJournalEvent } from "./session-journal.js";
import {
  aggregateTaskGoalOutcome,
  CommandLedger,
  feedbackKind,
  feedbackMatchesLedgerEntry,
  isPhysicalLaunchAction,
  summarizeTaskGoalAttempts,
  type CommandLedgerEntry as TaskGoalCommandLedgerEntry,
  type EngineFeedback,
  type PlatformOutcome,
} from "./command-ledger.js";
import {
  DEFAULT_ASYNCHRONOUS_EFFECT_TIMEOUT_TICKS,
  DEFAULT_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
  PlatformOutcomeEvaluator,
} from "./platform-outcome-evaluator.js";
import {
  ResourceLockManager,
  type ResourceLock,
} from "./resource-lock-manager.js";
import type { TaskGoal } from "./task-goal-types.js";
import type { ExecutorCatalogEntry } from "./executor-catalog.js";
import {
  agentCommandFromDispatchPlan,
  commandFromDispatchPlan,
  compileTaskGoalDispatchPlan,
  executorContractReadiness,
  platformOutcomeFromAgentCommandState,
  resourceLockIdsForDispatchPlan,
  taskGoalWithEffectiveSuccessCriteria,
} from "./task-goal-dispatch.js";
import { taskGoalCoordinationAdmission } from "./task-goal-coordination.js";
import {
  enrichSnapshotWorldEvents,
  normalizeWorldEventDisplays,
} from "./world-event-display.js";
import { domainProfile } from "./domain-config.js";
import { nextRuntimeTraceId } from "./runtime-trace-id.js";
import { PreTaskTrackFusionLedger } from "./pre-task-track-fusion.js";
import type { FactionRunScope } from "./faction-registry.js";

type ScenarioLoadInput = {
  recordSig: string;
  workspacePath: string;
};

type SessionStartMode = "observe" | "decide";

type SessionStartInput = {
  recordSig: string;
  workflow?: string;
  mode?: SessionStartMode;
  autoWorldTick?: boolean;
  autoDecision?: boolean;
  autoSchedule?: boolean;
};

type NormalizedSessionStartInput = {
  recordSig: string;
  workflow: string;
  mode: SessionStartMode;
  autoWorldTick: boolean;
  autoDecision: boolean;
};

type DecisionPhase = "not_started" | "deciding" | "completed" | "stopped";
type OodaPhase = "observe" | "orient" | "decide" | "act";

type OodaEventSummary = {
  eventId: string;
  type: string;
  phase: OodaPhase;
  operation?: string;
  label: string;
  targetId?: string;
  agentId?: string;
  commandId?: string;
  tickId?: number;
  simTime?: number;
  sourceSubsystem?: string;
  payload: Record<string, unknown>;
};

type OodaEventState = {
  counts: Record<OodaPhase, number>;
  latestByPhase: Partial<Record<OodaPhase, OodaEventSummary>>;
  recent: OodaEventSummary[];
  lastEventId?: string;
  lastUpdatedAt?: string;
};

type RuntimeCommandLedgerEntry = {
  key: string;
  commandId: string;
  action: string;
  agentId?: string;
  targetId?: string;
  status: "pending" | "accepted" | "rejected";
  firstTickId: number;
  lastTickId: number;
  firstSeenMs: number;
  lastSeenMs: number;
  expiresAtMs: number;
  resultStatus?: string;
};

type ExecutorSummary = {
  executorId: string;
  handlesGoalTypes: string[];
  handlesTodoTypes: string[];
  supportsExecuteTodo: boolean;
  runtimeBinding?: RuntimeActionBinding;
  agentExecutor?: ExecutorCatalogEntry;
  display: ExecutorDisplayModel;
};

type ExecutorGoalMapping = {
  goalId: string;
  goalType: string;
  title: string;
  matchKey: string;
  selectedExecutorId: string | null;
  candidateExecutorIds: string[];
  available: boolean;
};

type ExecutorTodoMapping = {
  todoId: string;
  title: string;
  state: TodoState;
  goalId: string;
  executorId: string;
  executorAvailable: boolean;
  supportsExecuteTodo: boolean;
  handlesTodoTypes: string[];
  runtimeBinding?: RuntimeActionBinding;
  dependsOn: string[];
  trigger: TodoTrigger;
  lastCommandIds: string[];
  blockedReason: string | null;
};

type ExecutorState = {
  recordSig: string;
  enabled: boolean;
  executorCount: number;
  executors: ExecutorSummary[];
  runtimeExecutorCount: number;
  runtimeExecutors: ExecutorSummary[];
  systemExecutors: ExecutorSummary[];
  agentExecutorCount: number;
  agentExecutors: ExecutorCatalogEntry[];
  agentCatalogHealth: ReturnType<TaskGoalRuntime["catalog"]["health"]>;
  goalMappings: ExecutorGoalMapping[];
  todoMappings: ExecutorTodoMapping[];
};

type TodoSummaryWithDisplay = TodoSummary & {
  recordSig: string;
  displayItems: TodoDisplayModel[];
};

type SessionState = {
  recordSig: string;
  workflow: string;
  workspacePath: string;
  workspaceVersion: string;
  status: "running" | "stopped";
  tickHz: number;
  decisionMode: "baseline" | "idle" | "active" | "stopped";
  decisionPhase: DecisionPhase;
  tickId: number;
  tickPromise?: Promise<void> | null;
  decisionPromise?: Promise<void> | null;
  pendingDecisionTickId?: number | null;
  lastDecisionStartedTickId?: number;
  lastDecisionCompletedTickId?: number;
  lastDispatch: string | null;
  activeAgents: string[];
  health: string;
  cpReachable: boolean;
  nominalTickHz: number;
  cpFailureCount: number;
  cpRetryDelayMs: number;
  cpDisconnectedAt?: string;
  cpNextRetryAt?: string;
  lastSnapshot?: RuntimeSnapshot;
  recentEvents: RuntimeEvent[];
  oodaEventState: OodaEventState;
  scheduler?: TickScheduler;
  unsubscribe?: () => void;
  tickHistory: Map<number, TickRecord>;
  blackboard: InMemoryBlackboard;
  messageBus: InMemoryMessageBus;
  agentPool: InMemoryAgentPool;
  decisionStrategy: DecisionStrategy;
  fastExecutorRegistry?: FastExecutorRegistry;
  todoScheduler?: TodoScheduler;
  todoSchedulerActive?: boolean;
  runtimeActionExecutorSignature?: string;
  slowDecision?: {
    status: "idle" | "running" | "completed" | "timeout" | "error";
    tickId?: number;
    startedAt?: string;
    completedAt?: string;
    durationMs?: number;
    error?: string;
    proposalCount?: number;
    approvedCommandCount?: number;
    traceId?: string;
    maxRuntimeMs?: number;
    timeoutBackoffMs?: number;
    backoffUntil?: string;
  };
  slowDecisionPromise?: Promise<void> | null;
  slowDecisionAbortController?: AbortController | null;
  slowDecisionLastStartedMs?: number;
  slowDecisionBackoffUntilMs?: number;
  commandLedger: Map<string, RuntimeCommandLedgerEntry>;
  commandIdToLedgerKey: Map<string, string>;
  planReducer?: import("../blackboard/plan-reducer.js").PlanReducer;
  taskGoalRuntime?: TaskGoalRuntime;
  taskGoalCommandLedger?: CommandLedger;
  taskGoalResourceLocks?: ResourceLockManager;
  taskGoalOutcomeEvaluator?: PlatformOutcomeEvaluator;
  preTaskTrackFusion?: PreTaskTrackFusionLedger;
  taskGoalContractWaits?: Map<string, {
    code: "executor_contract_unavailable";
    executorId: string;
    catalogVersion: string;
    reason: string;
    sinceTick: number;
    lastCheckedTick: number;
  }>;
};

export class RuntimeAgentLoopLlmProvider implements AgentLoopLlmProvider {
  constructor(
    private config: RuntimeAgentConfig,
    private logger: pino.Logger,
    private scope?: FactionRunScope,
    private recoveryPolicy: {
      timeoutMs: number;
      maxCompletionTokens: number;
    } = {
      timeoutMs: 60_000,
      maxCompletionTokens: 4_096,
    },
  ) {}

  async generate(
    jsonSchema: Record<string, unknown>,
    prompt: string,
    context?: { abortSignal?: AbortSignal; agentId: string; agentRunId: string; missionGoal?: import("./mission-goal.js").MissionGoal; onRequest?: (record: ModelRequestRecord) => void; requestClass?: "standard" | "recovery" },
  ): Promise<{ raw: string }> {
    if (this.config.llm.provider === "mock") {
      return {
        raw: JSON.stringify({
          patches: [],
          notes: ["mock agent-loop provider returned no TaskGoal patches"],
        }),
      };
    }

    const apiKey = this.config.llm.apiKey ?? process.env[this.config.llm.apiKeyEnv];
    if (!apiKey) {
      throw new Error(`missing api key for llm provider; expected ${this.config.llm.apiKeyEnv}`);
    }

    const model = this.config.models.defaults.planner;
    const startedAt = Date.now();
    const traceId = nextRuntimeTraceId("agent-loop", startedAt);
    const gateway = new LlmGateway(this.config);
    const splitPrompt = splitTaskGoalPromptForCache(prompt);
    const envelope = buildManualPromptEnvelope({
      workspaceId: context?.missionGoal?.scope.factionId ?? this.scope?.factionId ?? "task-goal-agent-loop",
      recordSig: context?.missionGoal?.scope.battleRunId ?? this.scope?.battleRunId ?? "task-goal-agent-loop",
      agentId: context?.agentId ?? "task-goal-agent-loop",
      stage: "task_goal",
      model,
      temperature: this.config.llm.temperature,
      stableSections: [
        {
          title: "系统",
          content: [
            "你是 runtime-agent 的 TaskGoal 决策 AgentLoop。",
            "只返回 JSON，不要输出 markdown。",
            "输出必须满足用户提示中的 TaskGoalPatch 约束。",
            `JSON schema hint: ${JSON.stringify(jsonSchema)}`,
          ].join("\n"),
        },
        ...splitPrompt.stableSections,
      ],
      dynamicPayload: splitPrompt.dynamicPayload,
      outputSchemaHint: outputSchemaHintForStage("task_goal"),
    });
    const requestTimeoutMs = context?.requestClass === "recovery"
      ? this.recoveryPolicy.timeoutMs
      : 120_000;
    const { content, payload } = await gateway.runPromptEnvelope(envelope, {
      abortSignal: context?.abortSignal ? AbortSignal.any([context.abortSignal, AbortSignal.timeout(requestTimeoutMs)]) : AbortSignal.timeout(requestTimeoutMs),
      maxCompletionTokens: context?.requestClass === "recovery"
        ? this.recoveryPolicy.maxCompletionTokens
        : undefined,
      startedAt,
      requestContext: context?.onRequest ? { agentId: context.agentId, agentRunId: context.agentRunId, onRequest: context.onRequest } : undefined,
      debugContext: {
        roundId: context?.agentRunId ?? traceId,
        traceId,
        kind: "agent_loop",
        recordSig: context?.missionGoal ? JSON.stringify([context.missionGoal.scope.recordSig, context.missionGoal.scope.battleRunId, context.missionGoal.scope.factionId]) : this.scope ? JSON.stringify([this.scope.recordSig, this.scope.battleRunId, this.scope.factionId]) : "task-goal-agent-loop",
        agentId: context?.agentId ?? "task-goal-agent-loop",
        tickId: 0,
      },
    });
    void writeLlmDebugEntry({
      traceId,
      stage: "response_full",
      kind: "agent_loop",
      recordSig: context?.missionGoal ? JSON.stringify([context.missionGoal.scope.recordSig, context.missionGoal.scope.battleRunId, context.missionGoal.scope.factionId]) : this.scope ? JSON.stringify([this.scope.recordSig, this.scope.battleRunId, this.scope.factionId]) : "task-goal-agent-loop",
      agentId: context?.agentId ?? "task-goal-agent-loop",
      model,
      payload: {
        durationMs: Date.now() - startedAt,
        content,
        usage: payload.usage ?? null,
        taskGoalPromptSplit: splitPrompt.stats,
      },
    }).catch((error) => {
      this.logger.debug({ err: error }, "failed to write agent loop llm debug log");
    });
    return { raw: content };
  }
}

export class RuntimeManager {
  #controlPlane: ControlPlaneGateway;
  #audit: RuntimeAuditLogger;
  #logger: pino.Logger;
  #config: RuntimeAgentConfig;
  #configPath?: string;
  #agentExecutor: AgentExecutor;
  #llmProvider: LlmProvider;
  #commandGate = new CommandGate();
  #simulationDetector = new SimulationDetector();
  #tickFinalizer: TickFinalizer;
  #scenarios = new Map<string, LoadedScenario>();
  #sessions = new Map<string, SessionState>();
  #lastV1AutoDiscoveryAt = 0;
  #v1AutoReconnectPromise: Promise<boolean> | null = null;
  #factionScope?: FactionRunScope;
  #modelRequests: ModelRequestRecord[] = [];

  constructor(input: {
    controlPlane: ControlPlaneGateway;
    audit: RuntimeAuditLogger;
    logger: pino.Logger;
    config: RuntimeAgentConfig;
    configPath?: string;
    agentExecutor: AgentExecutor;
    llmProvider?: LlmProvider;
    factionScope?: FactionRunScope;
  }) {
    this.#controlPlane = input.controlPlane;
    this.#audit = input.audit;
    this.#logger = input.logger;
    this.#config = input.config;
    this.#configPath = input.configPath;
    this.#agentExecutor = input.agentExecutor;
    this.#llmProvider = input.llmProvider ?? createLlmProvider(input.config);
    this.#factionScope = input.factionScope;
    this.#tickFinalizer = this.#createTickFinalizer(input.controlPlane);
  }

  #createTickFinalizer(controlPlane: ControlPlaneGateway): TickFinalizer {
    return new TickFinalizer({
      controlPlane,
      audit: this.#audit,
      commandGate: this.#commandGate,
      logger: this.#logger,
    });
  }

  #replaceControlPlane(controlPlane: ControlPlaneGateway): void {
    this.#controlPlane = controlPlane;
    this.#tickFinalizer = this.#createTickFinalizer(controlPlane);
    for (const [recordSig, scenario] of this.#scenarios) {
      this.#configureControlPlaneDomain(recordSig, scenario);
    }
  }

  async #maybeAutoReconnectV1(reason: string): Promise<boolean> {
    if (!(this.#controlPlane instanceof LegacyV1ControlPlane)) {
      return false;
    }
    if (process.env.CONTROL_PLANE_AUTO_DISCOVER_V1 !== "1") {
      return false;
    }
    if (this.#v1AutoReconnectPromise) {
      return this.#v1AutoReconnectPromise;
    }

    const now = Date.now();
    if (now - this.#lastV1AutoDiscoveryAt < 1_000) {
      return false;
    }
    this.#lastV1AutoDiscoveryAt = now;

    this.#v1AutoReconnectPromise = (async () => {
      const procRoot = process.env.CONTROL_PLANE_AUTO_DISCOVER_PROC_ROOT;
      const discovered = discoverV1ControlPlaneFromProc(procRoot);
      if (!discovered || discovered.groupName === "static") {
        return false;
      }

      const current = this.#controlPlane as LegacyV1ControlPlane;
      if (
        current.hubUrl === discovered.hubUrl &&
        current.hubManagerUrl === discovered.hubManagerUrl &&
        current.wsUrl === discovered.wsUrl
      ) {
        return false;
      }

      const next = new LegacyV1ControlPlane({
        hubUrl: discovered.hubUrl,
        hubManagerUrl: discovered.hubManagerUrl,
        recordSig: process.env.CONTROL_PLANE_RECORD_SIG ?? discovered.groupName,
        requestTimeoutMs: this.#config.controlPlane.requestTimeoutMs,
        logger: this.#logger,
        wsUrl: discovered.wsUrl,
        ...(current.iffcode ? { iffcode: current.iffcode } : {}),
      });

      const candidateHealth = await next.healthCheck();
      if (!candidateHealth.ok) {
        next.close();
        this.#logger.warn(
          {
            reason,
            groupName: discovered.groupName,
            hubUrl: discovered.hubUrl,
            hubManagerUrl: discovered.hubManagerUrl,
            error: candidateHealth.error,
          },
          "ignored unreachable v1 dynamic control-plane discovery candidate",
        );
        return false;
      }

      this.#replaceControlPlane(next);
      this.#config.controlPlane.baseUrl = discovered.hubUrl;
      this.#config.controlPlane.hubUrl = discovered.hubUrl;
      this.#config.controlPlane.hubManagerUrl = discovered.hubManagerUrl;
      this.#config.controlPlane.wsUrl = discovered.wsUrl;
      this.#resubscribeRunningSessions();
      current.close();

      this.#logger.warn(
        {
          reason,
          groupName: discovered.groupName,
          hubUrl: discovered.hubUrl,
          hubManagerUrl: discovered.hubManagerUrl,
          wsUrl: discovered.wsUrl,
        },
        "auto-reconnected v1 control plane to dynamic gaeactor group",
      );
      return true;
    })().finally(() => {
      this.#v1AutoReconnectPromise = null;
    });

    return this.#v1AutoReconnectPromise;
  }

  #subscribeSessionEvents(session: SessionState): void {
    session.unsubscribe?.();
    const subscription = this.#controlPlane.subscribeEvents({
      recordSig: session.recordSig,
      onEvent: (event) => {
        this.#pushSessionEvent(session, event);
        const stoppedReason = this.#findStoppedReasonFromEvent(event);
        if (stoppedReason) {
          this.#markSessionStopped(session, stoppedReason);
        }
      },
      onError: (error) => {
        this.#logger.warn(
          { err: error, recordSig: session.recordSig },
          "control-plane event stream error",
        );
      },
    });
    session.unsubscribe = () => subscription.close();
  }

  #resubscribeRunningSessions(): void {
    for (const session of this.#sessions.values()) {
      if (session.status !== "running") continue;
      this.#subscribeSessionEvents(session);
    }
  }

  #configureControlPlaneDomain(recordSig: string, scenario: LoadedScenario): void {
    if (!(this.#controlPlane instanceof LegacyV1ControlPlane)) {
      return;
    }
    this.#controlPlane.configureDomainProfile({
      recordSig,
      domainProfile: domainProfile(scenario),
    });
  }

  async loadScenario(input: ScenarioLoadInput) {
    const scenario = await loadScenarioWorkspace(input);
    this.#scenarios.set(input.recordSig, scenario);
    this.#configureControlPlaneDomain(input.recordSig, scenario);

    return {
      recordSig: input.recordSig,
      status: "loaded" as const,
      agents: scenario.agents.length,
      workflows: scenario.workflows.length,
      workspaceVersion: scenario.workspaceVersion ?? "unversioned",
    };
  }

  async assertScenarioWorkspaceCurrent(recordSig: string) {
    const loaded = this.#requireScenario(recordSig);
    const current = await loadScenarioWorkspace({
      recordSig,
      workspacePath: loaded.workspacePath,
    });
    if (loaded.workspaceVersion && current.workspaceVersion !== loaded.workspaceVersion) {
      throw new Error(
        "WORKSPACE_CHANGED_REATTACH_REQUIRED: Agent workspace 已在接入后发生变化，请重新接入后再开始决策",
      );
    }
    return {
      workspacePath: loaded.workspacePath,
      workspaceVersion: loaded.workspaceVersion ?? "unversioned",
      agentIds: loaded.agents.map((agent) => agent.agentId),
    };
  }

  #normalizeSessionStart(input: SessionStartInput): NormalizedSessionStartInput {
    const mode = input.mode ?? "observe";
    if (input.autoSchedule !== undefined) {
      return {
        recordSig: input.recordSig,
        workflow: input.workflow ?? "default",
        mode,
        autoWorldTick: input.autoSchedule,
        autoDecision: input.autoSchedule,
      };
    }
    if (mode === "decide") {
      return {
        recordSig: input.recordSig,
        workflow: input.workflow ?? "default",
        mode,
        autoWorldTick: true,
        autoDecision: true,
      };
    }
    return {
      recordSig: input.recordSig,
      workflow: input.workflow ?? "default",
      mode,
      autoWorldTick: input.autoWorldTick ?? true,
      autoDecision: input.autoDecision ?? false,
    };
  }

  async startSession(input: SessionStartInput) {
    const normalized = this.#normalizeSessionStart(input);
    const scenario = this.#requireScenario(normalized.recordSig);
    const workflow = scenario.workflows.find((entry) => entry.name === normalized.workflow);
    if (!workflow) {
      throw new Error(`workflow not found: ${normalized.workflow}`);
    }

    await this.stopSession({ recordSig: normalized.recordSig }).catch(() => undefined);
    this.#modelRequests = [];

    await this.#maybeAutoReconnectV1("start_session");

    // Pre-flight: verify control plane is reachable before committing session
    const cpHealth = await this.#controlPlane.healthCheck();
    if (!cpHealth.ok) {
      throw new Error(`Control plane unreachable: ${cpHealth.error ?? "connection refused"}`);
    }

    const fastExecutorRegistry = createDefaultFastExecutorRegistry();
    const taskGoalRuntime = await this.#createTaskGoalRuntime(scenario);
    const taskGoalActive = taskGoalRuntime?.config.enabled && taskGoalRuntime.config.mode === "active";
    const trackFusionConfig = scenario.runtime.taskGoal?.trackFusion;

    const initialTickHz = this.#simulationDetector.resolveInitialTickHz(
      scenario,
      this.#config.runtime.defaultTickHz,
    );
    const session: SessionState = {
      recordSig: normalized.recordSig,
      workflow: workflow.name,
      workspacePath: scenario.workspacePath,
      workspaceVersion: scenario.workspaceVersion ?? "unversioned",
      status: "running",
      tickHz: initialTickHz,
      decisionMode: this.#simulationDetector.initialDecisionMode(scenario),
      decisionPhase: "not_started",
      tickId: 0,
      tickPromise: null,
      decisionPromise: null,
      pendingDecisionTickId: null,
      lastDecisionStartedTickId: 0,
      lastDecisionCompletedTickId: 0,
      lastDispatch: null,
      activeAgents: scenario.agents.map((agent) => agent.agentId),
      health: "starting",
      cpReachable: true,
      nominalTickHz: initialTickHz,
      cpFailureCount: 0,
      cpRetryDelayMs: 0,
      recentEvents: [],
      oodaEventState: this.#emptyOodaEventState(),
      tickHistory: new Map(),
      blackboard: new InMemoryBlackboard(),
      messageBus: new InMemoryMessageBus(),
      agentPool: new InMemoryAgentPool(),
      decisionStrategy:
        scenario.runtime.decisionArchitecture === "hybrid"
          ? new HybridAccelerationStrategy(fastExecutorRegistry)
          : new StagedPipelineStrategy(this.#agentExecutor),
      fastExecutorRegistry,
      todoSchedulerActive: false,
      slowDecision: { status: "idle" },
      slowDecisionPromise: null,
      slowDecisionAbortController: null,
      slowDecisionLastStartedMs: 0,
      slowDecisionBackoffUntilMs: 0,
      commandLedger: new Map(),
      commandIdToLedgerKey: new Map(),
      taskGoalRuntime,
      taskGoalCommandLedger: taskGoalActive ? new CommandLedger() : undefined,
      taskGoalResourceLocks: taskGoalActive ? new ResourceLockManager() : undefined,
      taskGoalOutcomeEvaluator: taskGoalActive
        ? new PlatformOutcomeEvaluator({
            feedbackTimeoutTicks: this.#positiveInteger(
              process.env.RUNTIME_AGENT_TASKGOAL_FEEDBACK_TIMEOUT_TICKS,
              30,
            ),
            asynchronousEffectTimeoutTicks: this.#positiveInteger(
              process.env.RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS,
              DEFAULT_ASYNCHRONOUS_EFFECT_TIMEOUT_TICKS,
            ),
            launchConfirmationTimeoutTicks: this.#positiveInteger(
              process.env.RUNTIME_AGENT_TASKGOAL_LAUNCH_CONFIRM_TIMEOUT_TICKS,
              30,
            ),
            projectileEffectReconciliationTicks: this.#positiveInteger(
              process.env.RUNTIME_AGENT_TASKGOAL_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
              DEFAULT_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
            ),
          })
        : undefined,
      preTaskTrackFusion: trackFusionConfig?.enabled
        ? new PreTaskTrackFusionLedger(trackFusionConfig)
        : undefined,
    };
    session.agentPool.loadAgents(scenario.agents);
    session.agentPool.activateAll(0);

    // MIR-162: load goals from scenario into Blackboard
    session.blackboard.loadGoalsFromScenario(scenario);

    const planData = (scenario.plans ?? [])[0]?.data ?? {};
    session.planReducer = new PlanReducer(
      session.blackboard.getStore(),
      createInitialPlan(
        String(planData.planId ?? scenario.recordSig), 0,
        planData as Record<string, unknown>,
      ),
      0,
    );

    if (
      scenario.runtime.slowDecision?.enabled &&
      scenario.runtime.slowDecision.todoEnabled &&
      session.fastExecutorRegistry
    ) {
      session.todoScheduler = this.#createTodoScheduler({
        scenario,
        session,
      });
    }

    this.#sessions.set(normalized.recordSig, session);
    this.#subscribeSessionEvents(session);

    try {
      await this.#applyScenarioRuntimeTuning({
        scenario,
        recordSig: normalized.recordSig,
        session,
      });
      await this.runWorldTick(normalized.recordSig);
      if (normalized.autoDecision) {
        await this.startDecision({
          recordSig: normalized.recordSig,
          runOnce: true,
        });
      }
    } catch (error) {
      // First tick failed — clean up zombie session
      session.scheduler?.stop();
      session.todoScheduler?.stop();
      session.unsubscribe?.();
      this.#sessions.delete(normalized.recordSig);
      throw error;
    }
    if (normalized.autoWorldTick) {
      session.scheduler = new TickScheduler(session.tickHz, async () => {
        try {
          await this.runWorldTick(normalized.recordSig);
        } catch (error) {
          if (!this.#isControlPlaneUnavailableError(error)) {
            session.health = "error";
            this.#logger.error(
              { err: error, recordSig: normalized.recordSig },
              "runtime tick failed",
            );
          }
        }
      });
      session.scheduler.start();
    }

    return {
      recordSig: normalized.recordSig,
      status: "started" as const,
      tickHz: session.tickHz,
      mode: normalized.mode,
      autoWorldTick: normalized.autoWorldTick,
      autoDecision: normalized.autoDecision,
      decisionPhase: session.decisionPhase,
      todoSchedulerActive: Boolean(session.todoSchedulerActive),
    };
  }

  async startDecision(input: { recordSig: string; runOnce?: boolean }) {
    const existingBeforeDecision = this.#sessions.get(input.recordSig);
    const session = await this.#ensureDecisionSession(input.recordSig);
    const scenario = this.#requireScenario(input.recordSig);
    await this.assertScenarioWorkspaceCurrent(input.recordSig);
    if (session.status !== "running") {
      throw new Error(`session not running: ${input.recordSig}`);
    }
    await this.#ensureTaskGoalRuntimeForSession({
      scenario,
      session,
      reason: "start_decision",
    });
    if (!session.lastSnapshot) {
      await this.runWorldTick(input.recordSig);
    }
    if (!session.lastSnapshot) {
      throw new Error("world state not synced; decision cannot start");
    }
    if (this.#factionScope && !session.taskGoalRuntime?.state().globalGoals.some(goal => goal.source === "manual"))
      throw new Error("FINAL_GOAL_REQUIRED: set this faction's final goal before starting decisions");
    if (session.taskGoalRuntime?.state().globalGoals.some(goal => goal.executionReport))
      throw new Error("FINAL_GOAL_COMPLETED: reset the runtime before starting a new decision process");

    if (this.#config.llm.provider === "openai-compatible") {
      const readiness = await this.pingLLM();
      if (!readiness.ok) {
        throw new Error(`LLM_UNAVAILABLE: ${readiness.error ?? "模型连接检查失败"}`);
      }
    }

    const executorState = this.getExecutorState(input.recordSig);
    if (executorState.executors.length === 0 && !this.#factionScope) {
      throw new Error("no available executors; decision cannot start");
    }

    session.decisionPhase = "deciding";
    const taskGoalDecisionLoop = this.#taskGoalDecisionLoopEnabled(session, scenario);
    this.#logger.info(
      {
        recordSig: input.recordSig,
        runOnce: input.runOnce !== false,
        sessionStartedForDecision: existingBeforeDecision?.status !== "running",
        decisionLoop: taskGoalDecisionLoop ? "task_goal" : "legacy",
      },
      "runtime decision started",
    );
    if (session.lastSnapshot) {
      await this.#runTaskGoalRuntimeTick({
        scenario,
        session,
        snapshot: session.lastSnapshot,
        tickId: session.tickId,
        forceGlobalPlanning: input.runOnce !== false,
      });
    }
    const primeTodoBeforeDecision =
      Boolean(session.todoScheduler) &&
      scenario.runtime.decisionArchitecture !== "hybrid";
    if (primeTodoBeforeDecision) {
      session.todoSchedulerActive = true;
      if (input.runOnce !== false) {
        await session.todoScheduler!.runOnce();
      }
      session.todoScheduler?.start();
    }

    if (input.runOnce !== false) {
      this.#maybeStartDecisionCycle({
        scenario,
        session,
        recordSig: input.recordSig,
      });
      await this.waitForDecisionIdle(input.recordSig);
      if (session.todoScheduler && !primeTodoBeforeDecision) {
        session.todoSchedulerActive = true;
        await session.todoScheduler.runOnce();
      }
    } else if (session.todoScheduler) {
      session.todoSchedulerActive = true;
    }

    if (!primeTodoBeforeDecision) {
      session.todoScheduler?.start();
    }

    return {
      recordSig: input.recordSig,
      status: "decision_started" as const,
      decisionPhase: session.decisionPhase,
      todoSchedulerActive: Boolean(session.todoSchedulerActive),
      executorCount: executorState.executorCount,
      runtimeExecutorCount: executorState.runtimeExecutorCount,
      sessionStartedForDecision: existingBeforeDecision?.status !== "running",
      decisionLoop: taskGoalDecisionLoop ? "task_goal" : "legacy",
    };
  }

  async #ensureDecisionSession(recordSig: string): Promise<SessionState> {
    const existing = this.#sessions.get(recordSig);
    if (existing) {
      if (existing.status !== "running") {
        const scenario = this.#scenarios.get(recordSig);
        const workflow = existing.workflow ?? scenario?.workflows[0]?.name ?? "default";
        this.#logger.warn(
          { recordSig, workflow, previousStatus: existing.status },
          "runtime session is not running; restarting session before decision",
        );
        await this.startSession({
          recordSig,
          workflow,
          mode: "observe",
          autoWorldTick: true,
          autoDecision: false,
        });
        return this.#requireSession(recordSig);
      }
      return existing;
    }

    const scenario = this.#scenarios.get(recordSig);
    if (!scenario) {
      throw new Error(`session not found: ${recordSig}`);
    }

    const workflow = scenario.workflows[0]?.name ?? "default";
    this.#logger.info(
      { recordSig, workflow },
      "runtime session missing; starting session before decision",
    );
    await this.startSession({
      recordSig,
      workflow,
      mode: "observe",
      autoWorldTick: true,
      autoDecision: false,
    });
    return this.#requireSession(recordSig);
  }

  async stopSession(input: { recordSig: string }) {
    const session = this.#sessions.get(input.recordSig);
    if (!session) {
      throw new Error(`session not found: ${input.recordSig}`);
    }

    session.scheduler?.stop();
    session.todoScheduler?.stop();
    session.taskGoalRuntime?.orchestrator?.stop();
    session.todoSchedulerActive = false;
    session.unsubscribe?.();
    session.slowDecisionAbortController?.abort();
    session.slowDecisionAbortController = null;
    session.pendingDecisionTickId = null;
    session.status = "stopped";
    session.decisionMode = "stopped";
    session.decisionPhase = "stopped";
    session.health = "stopped";
    // Keep the session in the map so the frontend can still query it
    // (tick history, final state, etc.) and correctly display "已停止".
    // The scheduler has been stopped so no further ticks will run.

    this.#logger.info(
      { recordSig: input.recordSig, tickId: session.tickId },
      "runtime session stopped; scheduler and event subscription halted",
    );

    return {
      recordSig: input.recordSig,
      status: "stopped" as const,
    };
  }

  async #applyScenarioRuntimeTuning(input: {
    scenario: LoadedScenario;
    recordSig: string;
    session: SessionState;
  }) {
    const configureAgentRuntime =
      this.#controlPlane.configureAgentRuntime?.bind(this.#controlPlane);
    if (!configureAgentRuntime) {
      return;
    }

    const snapshot = await this.#controlPlane.getSnapshot({
      recordSig: input.recordSig,
      view: "compact",
    });
    if (snapshot.platforms.length === 0) {
      this.#logger.warn(
        { recordSig: input.recordSig },
        "skip scenario runtime tuning because initial snapshot has no platforms",
      );
      return;
    }
    input.session.lastSnapshot = snapshot;
    this.#refreshRuntimeActionExecutors(input.session, snapshot);

    const requests = this.#resolveScenarioRuntimeTuningRequests(
      input.scenario,
      snapshot,
    );
    for (const request of requests) {
      const platform = snapshot.platforms.find(
        (entry) => String(entry.agentId ?? entry.id ?? "") === request.agentId,
      );
      const currentNcycles = this.#numberValue(platform?.ncycles);
      if (
        request.ncycles !== undefined &&
        currentNcycles !== undefined &&
        Math.round(currentNcycles) === request.ncycles
      ) {
        continue;
      }

      const result = await configureAgentRuntime(request);
      this.#logger.info(
        {
          recordSig: input.recordSig,
          agentId: request.agentId,
          ncycles: request.ncycles,
          dt: request.dt,
          result,
        },
        "applied scenario runtime tuning",
      );
    }
  }

  #resolveScenarioRuntimeTuningRequests(
    scenario: LoadedScenario,
    snapshot: RuntimeSnapshot,
  ): Array<{ agentId: string; ncycles?: number; dt?: number }> {
    const requests = new Map<string, { agentId: string; ncycles?: number; dt?: number }>();
    for (const plan of scenario.plans ?? []) {
      const goals = Array.isArray(plan.data.goals) ? plan.data.goals : [];
      for (const rawGoal of goals) {
        const goal = this.#objectRecord(rawGoal);
        const desired = this.#objectRecord(goal.desired);
        const ncycles = this.#positiveIntegerValue(
          desired.ncycles ?? desired.runtimeNcycles ?? desired.updateNcycles,
        );
        const dt = this.#positiveNumberValue(desired.dt ?? desired.runtimeDt);
        if (ncycles === undefined && dt === undefined) {
          continue;
        }

        const platform = this.#selectRuntimeTuningPlatform(snapshot, goal);
        const agentId = String(platform?.agentId ?? platform?.id ?? "");
        if (!agentId) {
          continue;
        }

        requests.set(agentId, { agentId, ncycles, dt });
      }
    }
    return Array.from(requests.values());
  }

  #selectRuntimeTuningPlatform(
    snapshot: RuntimeSnapshot,
    goal: Record<string, unknown>,
  ): Record<string, unknown> | undefined {
    const selector = this.#objectRecord(goal.platformSelector);
    const label =
      this.#stringValue(selector.label) ??
      this.#parseLabelSubject(this.#stringValue(goal.subject));
    if (!label) {
      return snapshot.platforms[0];
    }

    const expected = label.toLowerCase();
    return (
      snapshot.platforms.find((platform) =>
        [
          platform.label,
          platform.agentLabel,
          platform.displayName,
          platform.agentName,
          platform.instanceName,
          platform.agentId,
          platform.id,
        ].some((value) => String(value ?? "").toLowerCase().includes(expected)),
      ) ?? snapshot.platforms[0]
    );
  }

  #parseLabelSubject(subject: string | undefined) {
    if (!subject) return undefined;
    const match = /^label:(.+)$/i.exec(subject.trim());
    return match?.[1]?.trim();
  }

  #stringValue(value: unknown) {
    return typeof value === "string" && value.trim().length > 0
      ? value.trim()
      : undefined;
  }

  #stringArray(value: unknown): string[] {
    if (Array.isArray(value)) {
      return value.map((item) => this.#stringValue(item))
        .filter((item): item is string => Boolean(item));
    }
    const single = this.#stringValue(value);
    return single ? [single] : [];
  }

  #numberValue(value: unknown) {
    const parsed = Number(value);
    return Number.isFinite(parsed) ? parsed : undefined;
  }

  #positiveNumberValue(value: unknown) {
    const parsed = this.#numberValue(value);
    return parsed !== undefined && parsed > 0 ? parsed : undefined;
  }

  #positiveIntegerValue(value: unknown) {
    const parsed = this.#positiveNumberValue(value);
    return parsed !== undefined ? Math.max(1, Math.round(parsed)) : undefined;
  }

  async runTick(
    recordSig: string,
    options: { waitForDecision?: boolean } = { waitForDecision: true },
  ) {
    await this.runWorldTick(recordSig);
    if (options.waitForDecision ?? true) {
      await this.waitForDecisionIdle(recordSig);
    }
  }

  async runWorldTick(recordSig: string) {
    const session = this.#requireSession(recordSig);
    if (session.status !== "running") {
      return;
    }
    if (session.tickPromise) {
      return session.tickPromise;
    }

    const tickPromise = this.#runWorldTickInternal(recordSig)
      .catch((error: unknown) => {
        if (this.#isControlPlaneUnavailableError(error)) {
          this.#markControlPlaneUnavailable(session, error);
        }
        throw error;
      })
      .finally(() => {
        if (session.tickPromise === tickPromise) {
          session.tickPromise = null;
        }
      });
    session.tickPromise = tickPromise;
    return tickPromise;
  }

  async waitForDecisionIdle(recordSig: string): Promise<void> {
    while (true) {
      const session = this.#requireSession(recordSig);
      const decisionPromise = session.decisionPromise;
      if (!decisionPromise) {
        return;
      }
      await decisionPromise;
    }
  }

  #isControlPlaneUnavailableError(error: unknown): boolean {
    const message = error instanceof Error ? error.message : String(error ?? "");
    const cause = error instanceof Error && error.cause
      ? error.cause instanceof Error ? error.cause.message : String(error.cause)
      : "";
    return /ECONNREFUSED|ECONNRESET|ETIMEDOUT|fetch failed|EVIDENCE_UNAVAILABLE|control plane unreachable/i
      .test(`${message} ${cause}`);
  }

  #markControlPlaneUnavailable(session: SessionState, error: unknown): void {
    const previousDelayMs = session.cpRetryDelayMs;
    session.cpFailureCount += 1;
    session.cpReachable = false;
    session.health = "waiting_control_plane";
    session.cpDisconnectedAt ??= new Date().toISOString();
    session.cpRetryDelayMs = Math.min(
      30_000,
      1_000 * (2 ** Math.min(5, Math.max(0, session.cpFailureCount - 1))),
    );
    session.cpNextRetryAt = new Date(Date.now() + session.cpRetryDelayMs).toISOString();
    session.tickHz = 1_000 / session.cpRetryDelayMs;
    session.scheduler?.updateTickHz(session.tickHz);
    if (session.cpFailureCount === 1 || previousDelayMs !== session.cpRetryDelayMs) {
      this.#logger.warn({
        recordSig: session.recordSig,
        retainedTickId: session.tickId,
        consecutiveFailures: session.cpFailureCount,
        retryDelayMs: session.cpRetryDelayMs,
        error: error instanceof Error ? error.message : String(error),
      }, "control plane unavailable; decision state frozen until reconnect");
    }
  }

  #markControlPlaneRecovered(session: SessionState): void {
    if (session.cpReachable && session.cpFailureCount === 0) return;
    const disconnectedAt = session.cpDisconnectedAt;
    const consecutiveFailures = session.cpFailureCount;
    session.cpReachable = true;
    session.cpFailureCount = 0;
    session.cpRetryDelayMs = 0;
    session.cpDisconnectedAt = undefined;
    session.cpNextRetryAt = undefined;
    session.tickHz = session.nominalTickHz;
    session.scheduler?.updateTickHz(session.tickHz);
    this.#logger.info({
      recordSig: session.recordSig,
      retainedTickId: session.tickId,
      disconnectedAt,
      consecutiveFailures,
      resumedTickHz: session.tickHz,
    }, "control plane reconnected; decision state resumed");
  }

  async #runWorldTickInternal(recordSig: string) {
    const scenario = this.#requireScenario(recordSig);
    const session = this.#requireSession(recordSig);

    await this.#maybeAutoReconnectV1("world_tick");
    const snapshot = await this.#controlPlane.getSnapshot({
      recordSig,
      view: "compact",
    });
    this.#markControlPlaneRecovered(session);
    session.tickId += 1;
    const tickId = session.tickId;
    this.#applyPreTaskTrackFusion(session, snapshot, tickId);

    const stoppedReason =
      this.#simulationDetector.findStoppedReasonFromSnapshot(snapshot);
    if (stoppedReason) {
      this.#recordStoppedTick({ session, scenario, snapshot, reason: stoppedReason });
      this.#markSessionStopped(session, stoppedReason);
      return;
    }

    if (snapshot.platforms.length === 0) {
      session.health = snapshot.health.gaeactor;
      session.cpReachable = true;
      this.#logger.warn(
        {
          recordSig,
          tickId,
          retainedPreviousSnapshot: Boolean(session.lastSnapshot?.platforms.length),
        },
        "world tick snapshot has no platforms; keeping previous runtime snapshot",
      );
      this.#recordIdleTick({ session, scenario, snapshot, reason: "empty_snapshot_no_platforms" });
      return;
    }

    await this.#ingestWorldSnapshot({ scenario, session, snapshot, tickId });
    if (session.decisionPhase === "deciding") {
      if (this.#taskGoalDecisionLoopEnabled(session, scenario)) {
        this.#recordIdleTick({
          session,
          scenario,
          snapshot,
          reason: "task_goal_active_loop",
        });
        return;
      }
      this.#maybeStartDecisionCycle({ scenario, session, recordSig });
    } else {
      this.#recordIdleTick({
        session,
        scenario,
        snapshot,
        reason: "decision_not_started",
      });
    }
  }

  async #ingestWorldSnapshot(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
  }): Promise<void> {
    const { scenario, session, snapshot, tickId } = input;
    session.lastSnapshot = snapshot;
    session.health = snapshot.health.gaeactor;
    session.cpReachable = true;
    this.#refreshRuntimeActionExecutors(session, snapshot);

    session.blackboard.populateFromSnapshot(snapshot, tickId);
    session.messageBus.setTickId(tickId);
    session.planReducer?.updateTick(tickId);
    await this.#ensureTaskGoalRuntimeForSession({
      scenario,
      session,
      reason: "world_tick",
    });
    await this.#runTaskGoalRuntimeTick({ scenario, session, snapshot, tickId });
    await this.#runTaskGoalActiveLoop({ scenario, session, snapshot, tickId });
  }

  #applyPreTaskTrackFusion(
    session: SessionState,
    snapshot: RuntimeSnapshot,
    tickId: number,
  ): void {
    const ledger = session.preTaskTrackFusion;
    if (!ledger) return;
    const result = ledger.fuse(snapshot, tickId);
    snapshot.tracks = result.tracks;
    for (const transition of result.transitions) {
      const { type: transitionType, ...transitionFields } = transition;
      void this.#audit.write({
        timestamp: new Date().toISOString(),
        type: `track_fusion.${transitionType}`,
        recordSig: session.recordSig,
        runtimeTick: tickId,
        ...transitionFields,
      });
      this.#logger.info(
        {
          recordSig: session.recordSig,
          runtimeTick: tickId,
          ...transitionFields,
        },
        `track_fusion.${transitionType}`,
      );
    }
    this.#logger.debug(
      {
        recordSig: session.recordSig,
        runtimeTick: tickId,
        nativeTrackCount: result.nativeTrackCount,
        synthesizedTrackCount: result.synthesizedTrackCount,
        collectingTrackCount: result.collectingTrackCount,
        confirmedTrackCount: snapshot.tracks.length,
      },
      "pre-task track fusion snapshot updated",
    );
  }

  #maybeStartDecisionCycle(input: {
    scenario: LoadedScenario;
    session: SessionState;
    recordSig: string;
  }): void {
    const { scenario, session, recordSig } = input;
    if (
      session.status !== "running" ||
      session.decisionPhase !== "deciding" ||
      !session.lastSnapshot
    ) {
      return;
    }
    if (session.decisionPromise) {
      session.pendingDecisionTickId = session.tickId;
      return;
    }
    if (this.#taskGoalDecisionLoopEnabled(session, scenario)) {
      session.pendingDecisionTickId = null;
      return;
    }

    const snapshot = session.lastSnapshot;
    const tickId = session.tickId;
    session.pendingDecisionTickId = null;
    session.lastDecisionStartedTickId = tickId;

    const decisionPromise = this.#runDecisionCycle({
      scenario,
      session,
      snapshot,
      recordSig,
      tickId,
    })
      .catch((error) => {
        session.health = "error";
        this.#logger.error(
          { err: error, recordSig, tickId },
          "runtime decision cycle failed",
        );
      })
      .finally(() => {
        if (session.decisionPromise === decisionPromise) {
          session.decisionPromise = null;
        }
        session.lastDecisionCompletedTickId = tickId;
        const pendingTickId = session.pendingDecisionTickId;
        if (
          session.status === "running" &&
          pendingTickId !== null &&
          pendingTickId !== undefined &&
          pendingTickId > tickId
        ) {
          session.pendingDecisionTickId = null;
          this.#maybeStartDecisionCycle({ scenario, session, recordSig });
        }
      });

    session.decisionPromise = decisionPromise;
  }

  #taskGoalDecisionLoopEnabled(session: SessionState, scenario: LoadedScenario): boolean {
    return Boolean(
      session.taskGoalRuntime?.config.enabled &&
        session.taskGoalRuntime.config.mode === "active" &&
        scenario.runtime.taskGoal?.decisionLoop === "task_goal",
    );
  }

  #todoSchedulerSourceMode(
    scenario: LoadedScenario,
    session: SessionState,
  ): TodoSchedulerSourceMode {
    const configured = scenario.runtime.taskGoal?.todoSourceMode;
    const taskGoalDecisionLoop = this.#taskGoalDecisionLoopEnabled(session, scenario);
    if (configured === "task_goal_executor" && !taskGoalDecisionLoop) {
      return "legacy_planner";
    }
    if (configured) return configured;
    return taskGoalDecisionLoop
      ? "task_goal_executor"
      : "legacy_planner";
  }

  async #runDecisionCycle(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    recordSig: string;
    tickId: number;
  }): Promise<void> {
    const { scenario, session, snapshot, recordSig, tickId } = input;
    if (session.status !== "running") {
      return;
    }
    if (scenario.runtime.decisionArchitecture === "hybrid") {
      await this.#runHybridTickInternal({ scenario, session, snapshot, recordSig, tickId });
      return;
    }

    const ctx: DecisionContext = {
      recordSig,
      tickId,
      scenario,
      snapshot,
      blackboard: session.blackboard,
      messageBus: session.messageBus,
      agentPool: session.agentPool,
      previousTicks: Array.from(session.tickHistory.values()),
      executionMemory: this.#commandGate.executionMemory(session.commandLedger),
      shouldContinue: () => session.status === "running",
      logger: this.#logger,
    };

    const result = await session.decisionStrategy.execute(ctx);

    if (session.status !== "running") {
      return;
    }

    // Post-decision pipeline (proposal log, gate, review, dispatch, audit,
    // cadence update, tick-history) delegated to TickFinalizer.
    const { proposals } = result;
    const finalizeInput = {
      recordSig,
      tickId,
      workflow: session.workflow,
      snapshot,
      proposals,
      rawReviewDecision: result.reviewDecision,
      scenario,
      logLabel: "tick",
      stageDesignator: "",
      extraEventPayload: { architecture: session.decisionStrategy.name },
      controlPlaneTrace: {
        backend: "gaeactor-cli",
        architecture: session.decisionStrategy.name,
      },
      commandNameFn: (command: Record<string, unknown>) =>
        String(command.name ?? ""),
      commandLedger: session.commandLedger,
      commandIdToLedgerKey: session.commandIdToLedgerKey,
      tickHistory: session.tickHistory,
      lastDispatch: session.lastDispatch,
      pushEvent: (
        eventId: string,
        type: string,
        tickId: number,
        simTime: number,
        payload: Record<string, unknown>,
      ) => {
        this.#pushDecisionEvent(session, {
          eventId, type, tickId, simTime, payload,
        });
      },
      blackboard: session.blackboard,
      onUpdateCadence: () => {
        const adaptiveTick = scenario.runtime.adaptiveTick;
        if (!adaptiveTick?.enabled) return;
        const activationReason = this.#simulationDetector.matchAdaptiveActivation(
          snapshot,
          adaptiveTick,
        );
        const nextMode: SessionState["decisionMode"] = activationReason
          ? "active"
          : "idle";
        const nextTickHz =
          nextMode === "active"
            ? adaptiveTick.activeTickHz
            : adaptiveTick.idleTickHz;
        if (
          session.decisionMode === nextMode &&
          Math.abs(session.tickHz - nextTickHz) < 0.0001
        ) {
          return;
        }
        session.decisionMode = nextMode;
        session.tickHz = nextTickHz;
        session.nominalTickHz = nextTickHz;
        session.scheduler?.updateTickHz(nextTickHz);
        this.#logger.info(
          {
            recordSig: session.recordSig,
            tickId,
            decisionMode: nextMode,
            tickHz: nextTickHz,
            activationReason: activationReason ?? undefined,
          },
          "runtime decision cadence updated",
        );
        this.#pushDecisionEvent(session, {
          eventId: `evt_decision_cadence_${session.recordSig}_${tickId}`,
          type: "decision_cadence_updated",
          tickId,
          simTime: snapshot.simTime,
          payload: {
            decisionMode: nextMode,
            tickHz: nextTickHz,
            activationReason: activationReason ?? null,
          },
        });
      },
    };
    await this.#tickFinalizer.finalize(finalizeInput);
    session.lastDispatch = finalizeInput.lastDispatch;
  }

  async #runHybridTickInternal(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    recordSig: string;
    tickId: number;
  }) {
    // Phase 1 slow decision trigger (background, not awaited)
    this.#maybeStartSlowDecision(input);
    const pluginResult = this.#runDecisionPluginIfEnabled(input);
    if (pluginResult) {
      await this.#finalizeDecisionPluginTick({
        ...input,
        proposals: pluginResult.proposals,
        reviewDecision: pluginResult.reviewDecision,
        metadata: pluginResult.metadata ?? {},
      });
      return;
    }
    // Fast path now goes through the unified strategy below
    // (HybridAccelerationStrategy dispatches to FastExecutorRegistry)
    // Delegate to the same unified tick finalization path
    await this.#runUnifiedTick(
      input.session,
      input.snapshot,
      input.scenario,
      input.recordSig,
      input.tickId,
      "hybrid fast",
      "hybrid_fast_",
      {
        architecture: "hybrid",
        lane: "fast",
        planId: (input.scenario.plans ?? [])[0]?.data?.planId ?? "unknown",
      },
    );
  }

  #runDecisionPluginIfEnabled(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
  }) {
    if (!this.#decisionPluginsEnabled(input.scenario)) {
      return undefined;
    }
    const registry = createDefaultDecisionPluginRegistry();
    const plugin = registry.select({
      scenario: input.scenario,
      snapshot: input.snapshot,
      tickId: input.tickId,
      previousTicks: Array.from(input.session.tickHistory.values()),
      executionMemory: this.#commandGate.executionMemory(input.session.commandLedger),
    }, this.#configuredDecisionPluginIds(input.scenario));
    if (!plugin) {
      return undefined;
    }
    return plugin.decide({
      scenario: input.scenario,
      snapshot: input.snapshot,
      tickId: input.tickId,
      previousTicks: Array.from(input.session.tickHistory.values()),
      executionMemory: this.#commandGate.executionMemory(input.session.commandLedger),
    });
  }

  async #finalizeDecisionPluginTick(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    recordSig: string;
    tickId: number;
    proposals: Proposal[];
    reviewDecision: ReviewDecision;
    metadata: Record<string, unknown>;
  }) {
    const finalizeInput = {
      recordSig: input.recordSig,
      tickId: input.tickId,
      workflow: input.session.workflow,
      snapshot: input.snapshot,
      proposals: input.proposals,
      rawReviewDecision: input.reviewDecision,
      scenario: input.scenario,
      logLabel: "hybrid fast plugin",
      stageDesignator: "hybrid_plugin_",
      extraEventPayload: {
        architecture: "decision-plugin",
        lane: "fast",
        ...input.metadata,
      },
      controlPlaneTrace: {
        backend: "gaeactor-cli",
        architecture: "decision-plugin",
        lane: "fast",
        ...input.metadata,
      },
      commandNameFn: (command: Record<string, unknown>) =>
        String((command.payload as Record<string, unknown>).action ?? command.name),
      commandLedger: input.session.commandLedger,
      commandIdToLedgerKey: input.session.commandIdToLedgerKey,
      tickHistory: input.session.tickHistory,
      lastDispatch: input.session.lastDispatch,
      pushEvent: (
        eventId: string,
        type: string,
        tickId: number,
        simTime: number,
        payload: Record<string, unknown>,
      ) => {
        this.#pushSessionEvent(input.session, {
          eventId,
          type,
          recordSig: input.session.recordSig,
          tickId,
          simTime,
          source: { subsystem: "runtime-agent" },
          payload,
        });
      },
      onUpdateCadence: () => undefined,
    };
    await this.#tickFinalizer.finalize({
      ...finalizeInput,
      blackboard: input.session.blackboard,
    });
    input.session.lastDispatch = finalizeInput.lastDispatch;
  }

  #decisionPluginsEnabled(scenario: LoadedScenario): boolean {
    const env = process.env.RUNTIME_AGENT_DECISION_PLUGINS_ENABLED;
    if (env !== undefined) {
      return env === "1" || env.toLowerCase() === "true";
    }
    return scenario.runtime.decisionPlugins?.enabled === true;
  }

  #configuredDecisionPluginIds(scenario: LoadedScenario): string[] {
    const env = process.env.RUNTIME_AGENT_DECISION_PLUGINS;
    if (env !== undefined) {
      return env.split(",").map((entry) => entry.trim()).filter(Boolean);
    }
    return scenario.runtime.decisionPlugins?.plugins ?? [];
  }

  async #runUnifiedTick(
    session: SessionState,
    snapshot: RuntimeSnapshot,
    scenario: LoadedScenario,
    recordSig: string,
    tickId: number,
    logLabel: string,
    stageDesignator: string,
    extraEventPayload: Record<string, unknown>,
  ) {
    const ctx: DecisionContext = {
      recordSig,
      tickId,
      scenario,
      snapshot,
      blackboard: session.blackboard,
      messageBus: session.messageBus,
      agentPool: session.agentPool,
      previousTicks: Array.from(session.tickHistory.values()),
      executionMemory: this.#commandGate.executionMemory(session.commandLedger),
      shouldContinue: () => session.status === "running",
      logger: this.#logger,
    };
    const result = await session.decisionStrategy.execute(ctx);
    if (session.status !== "running") return;

    const finalizeInput = {
      recordSig,
      tickId,
      workflow: session.workflow,
      snapshot,
      proposals: result.proposals,
      rawReviewDecision: result.reviewDecision,
      scenario,
      logLabel,
      stageDesignator,
      extraEventPayload: { architecture: session.decisionStrategy.name, ...extraEventPayload },
      controlPlaneTrace: { backend: "gaeactor-cli", architecture: session.decisionStrategy.name, ...extraEventPayload },
      commandNameFn: (command: Record<string, unknown>) =>
        (logLabel === "hybrid fast"
          ? String((command.payload as Record<string, unknown>).action ?? command.name)
          : String(command.name)),
      commandLedger: session.commandLedger,
      commandIdToLedgerKey: session.commandIdToLedgerKey,
      tickHistory: session.tickHistory,
      lastDispatch: session.lastDispatch,
      pushEvent: (
        eventId: string,
        type: string,
        tickId: number,
        simTime: number,
        payload: Record<string, unknown>,
      ) => {
        this.#pushSessionEvent(session, {
          eventId,
          type,
          recordSig: session.recordSig,
          tickId,
          simTime,
          source: { subsystem: "runtime-agent" },
          payload,
        });
      },
      onUpdateCadence: () => {
        const adaptiveTick = scenario.runtime.adaptiveTick;
        if (!adaptiveTick?.enabled) return;
        const isActive = this.#simulationDetector.matchAdaptiveActivation(snapshot, adaptiveTick) !== null;
        const shouldStayActive = this.#simulationDetector.shouldHoldActive(isActive);
        const nextMode: SessionState["decisionMode"] = shouldStayActive ? "active" : "idle";
        const nextHz = nextMode === "active" ? adaptiveTick.activeTickHz : adaptiveTick.idleTickHz;
        if (nextMode === session.decisionMode && Math.abs(session.tickHz - nextHz) < 0.0001) return;
        session.decisionMode = nextMode;
        session.tickHz = nextHz;
        session.nominalTickHz = nextHz;
        session.scheduler?.updateTickHz(nextHz);
      },
    };
    const bb = session.blackboard;
    await this.#tickFinalizer.finalize({ ...finalizeInput, blackboard: bb });
    session.lastDispatch = finalizeInput.lastDispatch;
  }

  #createTodoScheduler(input: {
    scenario: LoadedScenario;
    session: SessionState;
  }): TodoScheduler {
    const slowConfig = input.scenario.runtime.slowDecision!;
    return new TodoScheduler({
      intervalMs: slowConfig.todoIntervalMs,
      maxPerCycle: slowConfig.todoMaxPerCycle,
      llmAnalysisInterval: slowConfig.llmAnalysisInterval,
      sourceMode: this.#todoSchedulerSourceMode(input.scenario, input.session),
      logger: this.#logger,
      cycleInput: () => {
        this.#syncTaskGoalTodos(input.session, input.session.tickId);
        return {
          recordSig: input.session.recordSig,
          scenario: input.scenario,
          tickId: input.session.tickId,
          snapshot: input.session.lastSnapshot,
          blackboard: input.session.blackboard,
          executorRegistry: input.session.fastExecutorRegistry!,
          executionMemory: this.#commandGate.executionMemory(input.session.commandLedger),
          previousTicks: Array.from(input.session.tickHistory.values()),
        };
      },
      llmRunner: (prompt, context) => this.#runTodoPrompt(prompt, context),
      dispatchTodoOutput: (todo, output, cycleInput) =>
        this.#dispatchTodoOutput({
          scenario: input.scenario,
          session: input.session,
          todo,
          output,
          cycleInput,
      }),
      afterCycle: (cycleInput) => {
        this.#syncTaskGoalTodos(input.session, cycleInput.tickId);
      },
    });
  }

  async #createTaskGoalRuntime(
    scenario: LoadedScenario,
  ): Promise<TaskGoalRuntime | undefined> {
    if (!this.#taskGoalRuntimeRequested(scenario)) {
      return undefined;
    }

    const loaded = await loadAgentContracts(scenario.workspacePath);
    const errors = loaded.errors;
    const workspaceRules = [
      ["Workspace AGENTS", scenario.rules.agents], ["Workspace Soul", scenario.rules.soul],
      ["Workspace Tools", scenario.rules.tools], ["Workspace Scenario", scenario.rules.scenario],
      ["Workspace Memory", scenario.rules.memory], ["Workspace User", scenario.rules.user],
    ].filter((entry): entry is [string, string] => typeof entry[1] === "string" && entry[1].trim().length > 0);
    const sharedPrompt = [...new Map(workspaceRules.map(([label, content]) => [content.trim(), `# ${label}\n${content.trim()}`])).values()].join("\n\n");
    const contracts = loaded.contracts.map(contract => {
      if (this.#factionScope && contract.factionId && contract.factionId !== this.#factionScope.factionId)
        throw new Error(`agent ${contract.agentId} belongs to ${contract.factionId}, not ${this.#factionScope.factionId}`);
      const promptBody = sharedPrompt ? `${sharedPrompt}\n\n# Agent Role\n${contract.promptBody}` : contract.promptBody;
      return { ...contract, factionId: this.#factionScope?.factionId ?? contract.factionId,
        promptBody, sourceHash: createHash("sha256").update(contract.sourceHash + promptBody).digest("hex") };
    });
    for (const error of errors) {
      this.#logger.warn(
        {
          filePath: error.filePath,
          code: error.code,
          details: error.details,
        },
        error.message,
      );
    }

    if (contracts.length === 0) {
      return undefined;
    }

    const slowDecision = scenario.runtime.slowDecision;
    const taskGoalConfig = scenario.runtime.taskGoal;
    const mode = this.#taskGoalRuntimeMode(scenario);
    const runtime = new TaskGoalRuntime({
      enabled: true,
      mode,
      decisionIntervalTicks: this.#positiveInteger(
        process.env.RUNTIME_AGENT_TASKGOAL_DECISION_INTERVAL_TICKS,
        slowDecision?.llmAnalysisInterval ?? 5,
      ),
      maxDecisionIntervalTicks: this.#positiveInteger(
        process.env.RUNTIME_AGENT_TASKGOAL_MAX_DECISION_INTERVAL_TICKS,
        taskGoalConfig?.maxDecisionIntervalTicks ?? 160,
      ),
      decisionBackoffMultiplier: this.#positiveNumber(
        process.env.RUNTIME_AGENT_TASKGOAL_DECISION_BACKOFF_MULTIPLIER,
        taskGoalConfig?.decisionBackoffMultiplier ?? 2,
      ),
      maxDeterministicReplans: this.#nonNegativeInteger(
        process.env.RUNTIME_AGENT_TASKGOAL_MAX_DETERMINISTIC_REPLANS,
        taskGoalConfig?.maxDeterministicReplans ?? 2,
      ),
      globalPlanningEnabled: this.#booleanValue(
        process.env.RUNTIME_AGENT_TASKGOAL_GLOBAL_PLANNING_ENABLED,
        taskGoalConfig?.globalPlanningEnabled ?? true,
      ),
      autoCompleteGlobalGoalOnChildSuccess: this.#optionalBooleanValue(
        process.env.RUNTIME_AGENT_TASKGOAL_AUTO_COMPLETE_GLOBAL_GOAL,
        taskGoalConfig?.autoCompleteGlobalGoalOnChildSuccess,
      ),
      eventDriven: {
        enabled: this.#booleanValue(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_DRIVEN_ENABLED,
          taskGoalConfig?.eventDriven?.enabled ?? false,
        ),
        defaultDebounceTicks: this.#nonNegativeInteger(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_DEBOUNCE_TICKS,
          taskGoalConfig?.eventDriven?.defaultDebounceTicks ?? 1,
        ),
        defaultMaxBatchSize: this.#positiveInteger(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_MAX_BATCH_SIZE,
          taskGoalConfig?.eventDriven?.defaultMaxBatchSize ?? 8,
        ),
        maxTriggersPerTick: this.#positiveInteger(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_MAX_TRIGGERS_PER_TICK,
          taskGoalConfig?.eventDriven?.maxTriggersPerTick ?? 12,
        ),
        maxRunsPerAgentPerTick: this.#positiveInteger(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_MAX_RUNS_PER_AGENT_PER_TICK,
          taskGoalConfig?.eventDriven?.maxRunsPerAgentPerTick ?? 3,
        ),
        seenEventRetentionTicks: this.#positiveInteger(
          process.env.RUNTIME_AGENT_TASKGOAL_EVENT_RETENTION_TICKS,
          taskGoalConfig?.eventDriven?.seenEventRetentionTicks ?? 600,
        ),
      },
      stageGates: taskGoalConfig?.stageGates,
    });
    runtime.setContracts(contracts);
    runtime.initializeGlobalGoalsFromScenario(scenario, 0);
    runtime.initializeOrchestrator(
      new InMemoryApprovalTaskClient(),
      new AgentLoopRunner(new RuntimeAgentLoopLlmProvider(
        this.#config,
        this.#logger,
        this.#factionScope,
        {
          timeoutMs: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_RECOVERY_MODEL_TIMEOUT_MS,
            taskGoalConfig?.recoveryModelTimeoutMs ?? 60_000,
          ),
          maxCompletionTokens: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_RECOVERY_MAX_COMPLETION_TOKENS,
            taskGoalConfig?.recoveryMaxCompletionTokens ?? 4_096,
          ),
        },
      ), request => {
        this.#modelRequests.push(request);
        if (this.#modelRequests.length > 200) this.#modelRequests.splice(0, this.#modelRequests.length - 200);
      }),
      this.#audit,
    );
    return runtime;
  }

  async #ensureTaskGoalRuntimeForSession(input: {
    scenario: LoadedScenario;
    session: SessionState;
    reason: string;
  }): Promise<void> {
    const { scenario, session, reason } = input;
    if (session.taskGoalRuntime?.config.enabled) {
      return;
    }
    if (!this.#taskGoalRuntimeRequested(scenario)) {
      return;
    }

    const runtime = await this.#createTaskGoalRuntime(scenario);
    if (!runtime?.config.enabled) {
      this.#logger.warn(
        {
          recordSig: session.recordSig,
          reason,
          workspacePath: scenario.workspacePath,
        },
        "task goal runtime requested but no agent contracts were available",
      );
      return;
    }

    session.taskGoalRuntime = runtime;
    const taskGoalActive = runtime.config.mode === "active";
    session.taskGoalCommandLedger = taskGoalActive
      ? session.taskGoalCommandLedger ?? new CommandLedger()
      : undefined;
    session.taskGoalResourceLocks = taskGoalActive
      ? session.taskGoalResourceLocks ?? new ResourceLockManager()
      : undefined;
    session.taskGoalOutcomeEvaluator = taskGoalActive
      ? session.taskGoalOutcomeEvaluator ??
        new PlatformOutcomeEvaluator({
          feedbackTimeoutTicks: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_FEEDBACK_TIMEOUT_TICKS,
            30,
          ),
          asynchronousEffectTimeoutTicks: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_EFFECT_TIMEOUT_TICKS,
            DEFAULT_ASYNCHRONOUS_EFFECT_TIMEOUT_TICKS,
          ),
          launchConfirmationTimeoutTicks: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_LAUNCH_CONFIRM_TIMEOUT_TICKS,
            30,
          ),
          projectileEffectReconciliationTicks: this.#positiveInteger(
            process.env.RUNTIME_AGENT_TASKGOAL_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
            DEFAULT_PROJECTILE_EFFECT_RECONCILIATION_TICKS,
          ),
        })
      : undefined;
    this.#projectTaskGoalRuntimeState(session);
    this.#logger.info(
      {
        recordSig: session.recordSig,
        reason,
        mode: runtime.config.mode,
        contractCount: runtime.state().contractCount,
      },
      "task goal runtime attached to session",
    );
  }

  #taskGoalRuntimeRequested(scenario: LoadedScenario): boolean {
    const override = process.env.RUNTIME_AGENT_TASKGOAL_ENABLED;
    if (override !== undefined) {
      return ["1", "true", "yes", "on"].includes(override.toLowerCase());
    }
    if (scenario.runtime.taskGoal?.decisionLoop === "task_goal") {
      return true;
    }
    return Boolean(
      scenario.runtime.slowDecision?.enabled &&
        scenario.runtime.slowDecision?.todoEnabled,
    );
  }

  #taskGoalRuntimeMode(scenario: LoadedScenario): "shadow" | "active" {
    const value = process.env.RUNTIME_AGENT_TASKGOAL_MODE?.toLowerCase();
    if (value === "active" || value === "shadow") {
      return value;
    }
    if (
      scenario.runtime.taskGoal?.decisionLoop === "task_goal" ||
      scenario.runtime.taskGoal?.todoSourceMode === "task_goal_executor"
    ) {
      return "active";
    }
    return "shadow";
  }

  async #runTaskGoalRuntimeTick(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
    forceGlobalPlanning?: boolean;
  }): Promise<void> {
    const runtime = input.session.taskGoalRuntime;
    if (!runtime?.config.enabled) return;

    const usingAgentCatalog = await this.#refreshTaskGoalExecutorCatalog({
      runtime,
      session: input.session,
      tickId: input.tickId,
    });

    runtime.onTick({
      recordSig: input.session.recordSig,
      tickId: input.tickId,
      worldSnapshotHash: this.#snapshotHash(input.snapshot),
      eventCursor: this.#eventCursor(input.snapshot),
      executorRegistry: usingAgentCatalog ? undefined : input.session.fastExecutorRegistry,
      worldStateSummary: this.#taskGoalWorldStateSummary(input.snapshot, runtime),
      stageGateEvidenceState: buildTaskGoalStageGateEvidenceState(input.snapshot),
      recentEvents: this.#taskGoalRecentEvents(input.snapshot),
      sessionMemory: this.#taskGoalSessionMemory(input.session, input.snapshot),
      planningEnabled:
        input.session.decisionPhase === "deciding" &&
        this.#taskGoalDecisionLoopEnabled(input.session, input.scenario),
      forceGlobalPlanning: input.forceGlobalPlanning,
    });
    this.#syncTaskGoalTodos(input.session, input.tickId);
    if (
      input.session.decisionPhase === "deciding" &&
      runtime.globalGoals.some((goal) => Boolean(goal.executionReport))
    ) {
      input.session.todoScheduler?.stop();
      input.session.todoSchedulerActive = false;
      input.session.slowDecisionAbortController?.abort();
      input.session.slowDecisionAbortController = null;
      input.session.decisionPhase = "completed";
      this.#logger.info(
        { recordSig: input.session.recordSig, tickId: input.tickId },
        "final goal concluded; decision scheduling stopped",
      );
    }
  }

  async #refreshTaskGoalExecutorCatalog(input: {
    runtime: TaskGoalRuntime;
    session: SessionState;
    tickId: number;
  }): Promise<boolean> {
    const getCatalog = this.#controlPlane.getExecutorCatalog;
    const getContract = this.#controlPlane.getExecutorContract;
    if (!getCatalog || !getContract) {
      return input.runtime.catalog.isAgentApiCatalog();
    }

    const previous = input.runtime.catalog.health();
    try {
      const catalog = await getCatalog.call(this.#controlPlane, {
        scope: "all",
        view: "flat",
      });
      const catalogItems = catalog.executors ??
        (catalog.nodes ?? []).flatMap((node) => node.children);
      const shouldRefreshContracts =
        !input.runtime.catalog.isAgentApiCatalog() ||
        input.runtime.catalog.upstreamVersion() !== catalog.catalogVersion ||
        input.runtime.catalog.health().etag !== catalog.etag ||
        input.runtime.catalog.health().degraded;
      const executorIds = Array.from(new Set(catalogItems.map((item) => item.executorId)));
      const contractResults = shouldRefreshContracts
        ? await Promise.allSettled(
            executorIds.map((executorId) => getContract.call(this.#controlPlane, executorId)),
          )
        : [];
      const contracts = contractResults.flatMap((result) =>
        result.status === "fulfilled" ? [result.value] : []
      );
      const failedContractIds = contractResults.flatMap((result, index) =>
        result.status === "rejected" ? [executorIds[index]!] : []
      );
      input.runtime.catalog.loadFromAgentApi({
        catalog,
        contracts,
        registry: input.session.fastExecutorRegistry,
        tickId: input.tickId,
      });
      const current = input.runtime.catalog.health();
      if (
        previous.source !== "agent_api" ||
        previous.upstreamVersion !== current.upstreamVersion ||
        previous.degraded
      ) {
        this.#appendTaskGoalRuntimeEvent(input.runtime, {
          type: "executor.catalog.refreshed",
          tickId: input.tickId,
          catalogVersion: input.runtime.catalog.version(),
          source: "agent_api",
          etag: current.etag,
          executorCount: input.runtime.catalog.all().length,
          skippedExecutorIds: current.skippedExecutorIds ?? failedContractIds,
        });
      }
      if (failedContractIds.length > 0) {
        this.#logger.warn(
          {
            recordSig: input.session.recordSig,
            tickId: input.tickId,
            failedContractIds,
            retainedExecutorCount: input.runtime.catalog.all().length,
          },
          "Some executor contracts were unavailable; valid catalog entries were retained",
        );
      }
      return true;
    } catch (error) {
      const reason = error instanceof Error ? error.message : String(error);
      input.runtime.catalog.markAgentApiDegraded(reason, input.tickId);
      this.#logger.warn(
        {
          err: error,
          recordSig: input.session.recordSig,
          tickId: input.tickId,
          retainedAgentCatalog: input.runtime.catalog.isAgentApiCatalog(),
        },
        "Agent executor catalog refresh failed",
      );
      return input.runtime.catalog.isAgentApiCatalog();
    }
  }

  #syncTaskGoalTodos(session: SessionState, tickId: number): void {
    const runtime = session.taskGoalRuntime;
    if (!runtime?.config.enabled) return;
    // Active TaskGoals are dispatched by the AgentCommand loop. Mirroring them
    // into executable TODOs would dispatch the same action through the legacy
    // world-command/PoiCmd path and move the goal out of `validated` first.
    if (runtime.config.mode === "active") return;
    runtime.syncTaskGoalsToTodos({
      tickId,
      todos: session.blackboard.readTodoRegion(),
      writeTodo: (todo) => this.#writeTodo(session, todo),
    });
  }

  async #runTaskGoalActiveLoop(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
  }): Promise<void> {
    const runtime = input.session.taskGoalRuntime;
    if (!runtime?.config.enabled || runtime.config.mode !== "active") return;
    if (
      !input.session.taskGoalCommandLedger ||
      !input.session.taskGoalResourceLocks ||
      !input.session.taskGoalOutcomeEvaluator
    ) {
      return;
    }

    for (const lock of input.session.taskGoalResourceLocks.releaseExpired(input.tickId)) {
      this.#appendTaskGoalRuntimeEvent(runtime, {
        type: "resource.lock.changed",
        lock,
        reason: lock.releaseReason ?? "expired",
      });
    }

    await this.#evaluateTaskGoalCommandFeedback(input);
    runtime.reconcileExecutionOutcomes({
      recordSig: input.session.recordSig,
      tickId: input.tickId,
      worldSnapshotHash: this.#snapshotHash(input.snapshot),
      eventCursor: this.#eventCursor(input.snapshot),
      worldStateSummary: this.#taskGoalWorldStateSummary(input.snapshot, runtime),
      stageGateEvidenceState: buildTaskGoalStageGateEvidenceState(input.snapshot),
      recentEvents: this.#taskGoalRecentEvents(input.snapshot),
      sessionMemory: this.#taskGoalSessionMemory(input.session, input.snapshot),
      planningEnabled: false,
    });
    await this.#dispatchReadyTaskGoals(input);
    this.#projectTaskGoalRuntimeState(input.session);
  }

  async #evaluateTaskGoalCommandFeedback(input: {
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
  }): Promise<void> {
    const runtime = input.session.taskGoalRuntime!;
    const ledger = input.session.taskGoalCommandLedger!;
    const locks = input.session.taskGoalResourceLocks!;
    const evaluator = input.session.taskGoalOutcomeEvaluator!;
    const feedback = this.#engineFeedbackFromSnapshot(input.snapshot, input.tickId);

    for (const entry of ledger.list()) {
      if (ledger.isTerminal(entry.status)) {
        const taskGoal = runtime.graph.get(entry.taskGoalId);
        if (taskGoal?.state === "replan_required") {
          const targetId = this.#stringValue(
            taskGoal.successCriteria.targetId ?? taskGoal.successCriteria.target_id,
          );
          const acceptedEffects = this.#stringArray(taskGoal.successCriteria.acceptedTargetEffects)
            .map((value) => value.trim().toLowerCase());
          const target = targetId && acceptedEffects.length > 0
            ? input.snapshot.targets.find((candidate) => {
              const candidateId = this.#stringValue(
                candidate.targetId ?? candidate.id ?? candidate.canonicalTargetId,
              );
              const effects = [
                candidate.effectState,
                candidate.effect,
                candidate.status,
                candidate.state,
                candidate.result,
              ].map((value) => this.#stringValue(value)?.trim().toLowerCase())
                .filter((value): value is string => Boolean(value));
              return candidateId === targetId && effects.some((effect) =>
                acceptedEffects.some((accepted) => effect === accepted || effect.includes(accepted))
              );
            })
            : undefined;
          if (target && targetId) {
            const expectedEvent = this.#stringArray(
              taskGoal.successCriteria.events ?? taskGoal.successCriteria.eventTypes,
            )[0] ?? "target_effect_confirmed";
            const syntheticFeedback: EngineFeedback = {
              feedbackId: `snapshot-reconcile:${input.snapshot.snapshotRef ?? "unversioned"}:${entry.commandId}:${targetId}`,
              commandId: entry.commandId,
              type: expectedEvent,
              snapshotRef: input.snapshot.snapshotRef,
              payload: {
                eventType: expectedEvent,
                targetId,
                effectState: target.effectState ?? target.effect ?? target.status ?? target.state,
                effectSourceAgentId: target.effectSourceAgentId ?? target.effect_source_agent_id,
              },
              simTime: input.snapshot.simTime,
              receivedAtTick: input.tickId,
            };
            const catalogEntry = runtime.catalog.get(taskGoal.executorId);
            const effectiveTaskGoal = catalogEntry
              ? taskGoalWithEffectiveSuccessCriteria(catalogEntry, taskGoal)
              : taskGoal;
            const recovered = evaluator.evaluate({
              taskGoal: effectiveTaskGoal,
              command: entry,
              feedback: [syntheticFeedback],
              snapshot: input.snapshot,
              tickId: input.tickId,
              manualReviewRequired: false,
            });
            if (recovered.result === "succeeded") {
              const updated = ledger.recordOutcome(entry.commandId, recovered);
              this.#appendTaskGoalRuntimeEvent(runtime, {
                type: "dispatch.command.outcome",
                taskGoalId: entry.taskGoalId,
                commandId: entry.commandId,
                outcome: recovered,
              });
              this.#applyAggregatedTaskGoalOutcome({
                runtime,
                ledger,
                taskGoalId: entry.taskGoalId,
                tickId: input.tickId,
              });
              if (updated) this.#writeTaskGoalCommandLedger(input.session, updated);
            }
          }
        }
        continue;
      }
      if (!["waiting_launch_confirmation", "waiting_projectile_outcome", "waiting_feedback", "feedback_received", "engine_rejected"].includes(entry.status)) {
        continue;
      }
      const taskGoal = runtime.graph.get(entry.taskGoalId);
      if (!taskGoal) continue;
      const catalogEntry = runtime.catalog.get(taskGoal.executorId);
      const effectiveTaskGoal = catalogEntry
        ? taskGoalWithEffectiveSuccessCriteria(catalogEntry, taskGoal)
        : taskGoal;
      const agentCommandFeedback = await this.#agentCommandFeedback(
        entry,
        input.tickId,
      );
      const relatedFeedback = [
        ...feedback.filter((item) =>
        this.#feedbackMatchesCommand(item, entry),
        ),
        ...agentCommandFeedback.events,
      ];
      for (const item of relatedFeedback) {
        const updated = ledger.attachFeedback(entry.commandId, item, input.tickId);
        if (updated) {
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "dispatch.command.feedback",
            taskGoalId: entry.taskGoalId,
            commandId: entry.commandId,
            feedback: item,
          });
        }
        if (this.#feedbackConfirmsPhysicalLaunch(item)) {
          const evidence = this.#objectRecord(item.payload.evidence);
          const launched = ledger.recordLaunchConfirmation(
            entry.commandId,
            Object.keys(evidence).length > 0 ? evidence : item.payload,
            input.tickId,
          );
          if (launched) {
            runtime.transitionTaskGoal({
              taskGoalId: entry.taskGoalId,
              target: "waiting_projectile_outcome",
              tickId: input.tickId,
              reason: "engine confirmed physical launch; projectile is in flight",
            });
            this.#appendTaskGoalRuntimeEvent(runtime, {
              type: "dispatch.command.launch_confirmed",
              taskGoalId: entry.taskGoalId,
              commandId: entry.commandId,
              evidence: launched.launchEvidence,
              tickId: input.tickId,
            });
            this.#writeTaskGoalCommandLedger(input.session, launched);
          }
        }
        if (feedbackKind(item) === "projectile_terminal") {
          runtime.transitionTaskGoal({
            taskGoalId: entry.taskGoalId,
            target: "waiting_engine_feedback",
            tickId: input.tickId,
            reason: "authoritative projectile terminal received; reconciling target effect",
          });
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "dispatch.command.projectile_terminal",
            taskGoalId: entry.taskGoalId,
            commandId: entry.commandId,
            evidence: this.#objectRecord(item.payload.evidence),
            tickId: input.tickId,
          });
        }
      }

      if (agentCommandFeedback.status) {
        const plan = catalogEntry
          ? compileTaskGoalDispatchPlan({
              catalogEntry,
              taskGoal,
              snapshot: input.snapshot,
            })
          : undefined;
        const terminalOutcome = plan && !isPhysicalLaunchAction(entry.actionKeyword) && !relatedFeedback.some((item) =>
          this.#feedbackErrorCode(item) === "launch_not_established"
        )
          ? platformOutcomeFromAgentCommandState({
              commandId: entry.commandId,
              plan,
              state: agentCommandFeedback.status,
              tickId: input.tickId,
            })
          : undefined;
        if (terminalOutcome) {
          const updated = ledger.recordOutcome(entry.commandId, terminalOutcome);
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "dispatch.command.outcome",
            taskGoalId: entry.taskGoalId,
            commandId: entry.commandId,
            outcome: terminalOutcome,
          });
          this.#applyAggregatedTaskGoalOutcome({
            runtime,
            ledger,
            taskGoalId: entry.taskGoalId,
            tickId: input.tickId,
          });
          for (const lock of locks.releaseByCommand(
            entry.commandId,
            input.tickId,
            `outcome:${terminalOutcome.result}`,
          )) {
            this.#appendTaskGoalRuntimeEvent(runtime, {
              type: "resource.lock.changed",
              lock,
              reason: lock.releaseReason ?? `outcome:${terminalOutcome.result}`,
            });
          }
          if (updated) this.#writeTaskGoalCommandLedger(input.session, updated);
          continue;
        }
      }

      const latest = ledger.get(entry.commandId) ?? entry;
      const temporalEvidence = runtime.temporalEvidenceLedger.observe({
        taskGoal: effectiveTaskGoal,
        command: latest,
        feedback: relatedFeedback,
        tickId: input.tickId,
      });
      if (temporalEvidence.changed && temporalEvidence.state) {
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "temporal_evidence.updated",
          taskGoalId: entry.taskGoalId,
          commandId: entry.commandId,
          state: temporalEvidence.state,
          reason: temporalEvidence.reason,
        });
      }
      const outcome = evaluator.evaluate({
        taskGoal: effectiveTaskGoal,
        command: latest,
        feedback: relatedFeedback,
        snapshot: input.snapshot,
        tickId: input.tickId,
        temporalEvidence,
        manualReviewRequired: this.#taskGoalRequiresManualReview(runtime, effectiveTaskGoal),
      });
      if (outcome.result === "waiting") {
        continue;
      }

      const updated = ledger.recordOutcome(entry.commandId, outcome);
      this.#appendTaskGoalRuntimeEvent(runtime, {
        type: "dispatch.command.outcome",
        taskGoalId: entry.taskGoalId,
        commandId: entry.commandId,
        outcome,
      });
      this.#applyAggregatedTaskGoalOutcome({
        runtime,
        ledger,
        taskGoalId: entry.taskGoalId,
        tickId: input.tickId,
      });
      for (const lock of locks.releaseByCommand(
        entry.commandId,
        input.tickId,
        `outcome:${outcome.result}`,
      )) {
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "resource.lock.changed",
          lock,
          reason: lock.releaseReason ?? `outcome:${outcome.result}`,
        });
      }
      if (updated) {
        this.#writeTaskGoalCommandLedger(input.session, updated);
      }
    }
  }

  async #agentCommandFeedback(
    entry: TaskGoalCommandLedgerEntry,
    tickId: number,
  ): Promise<{ status?: string; events: EngineFeedback[] }> {
    const statusClient = this.#controlPlane.getAgentCommandStatus;
    const eventsClient = this.#controlPlane.getAgentCommandEvents;
    if (!statusClient && !eventsClient) return { events: [] };
    try {
      const [status, events] = await Promise.all([
        statusClient
          ? statusClient.call(this.#controlPlane, entry.commandId)
          : Promise.resolve(undefined),
        eventsClient
          ? eventsClient.call(this.#controlPlane, entry.commandId)
          : Promise.resolve([]),
      ]);
      this.#writeTaskGoalRuntimeAudit({
        type: "dispatch.command.status_polled",
        taskGoalId: entry.taskGoalId,
        commandId: entry.commandId,
        tickId,
        status,
        events,
      });
      return {
        status: status?.state,
        events: events.map((event, index) => ({
          feedbackId: `agent-command:${entry.commandId}:${event.timestamp}:${index}`,
          commandId: entry.commandId,
          type: event.state,
          payload: {
            source: "agent_command_event",
            state: event.state,
            reason: event.reason,
            error: event.error,
            evidence: event.evidence,
          },
          receivedAtTick: tickId,
        })),
      };
    } catch (error) {
      this.#logger.warn(
        { err: error, commandId: entry.commandId, tickId },
        "AgentCommand status/events query failed; retaining waiting state",
      );
      return { events: [] };
    }
  }

  async #dispatchReadyTaskGoals(input: {
    session: SessionState;
    snapshot: RuntimeSnapshot;
    tickId: number;
  }): Promise<void> {
    const runtime = input.session.taskGoalRuntime!;
    const ledger = input.session.taskGoalCommandLedger!;
    const locks = input.session.taskGoalResourceLocks!;

    for (const taskGoalId of input.session.taskGoalContractWaits?.keys() ?? []) {
      if (runtime.graph.get(taskGoalId)?.state !== "validated") {
        input.session.taskGoalContractWaits?.delete(taskGoalId);
      }
    }

    for (const goal of runtime.graph.list({ state: ["validated"] }).sort((left, right) => right.priority - left.priority)) {
      if (runtime.stageGateBlocker(goal)) {
        continue;
      }
      if (!this.#taskGoalDependenciesSucceeded(runtime, goal)) {
        continue;
      }
      if (!taskGoalCoordinationAdmission(runtime.graph, goal).allowed) {
        continue;
      }
      const catalogEntry = runtime.catalog.getAvailable(goal.executorId);
      if (!catalogEntry) {
        input.session.taskGoalContractWaits?.delete(goal.taskGoalId);
        runtime.transitionTaskGoal({
          taskGoalId: goal.taskGoalId,
          target: "replan_required",
          tickId: input.tickId,
          reason: `executor unavailable for active dispatch: ${goal.executorId}`,
        });
        continue;
      }
      const contractReadiness = executorContractReadiness(catalogEntry);
      if (!contractReadiness.ready) {
        const waits = input.session.taskGoalContractWaits ??= new Map();
        const previous = waits.get(goal.taskGoalId);
        const catalogVersion = runtime.catalog.version();
        waits.set(goal.taskGoalId, {
          code: contractReadiness.code,
          executorId: catalogEntry.executorId,
          catalogVersion,
          reason: contractReadiness.reason,
          sinceTick: previous?.sinceTick ?? input.tickId,
          lastCheckedTick: input.tickId,
        });
        if (
          !previous ||
          previous.executorId !== catalogEntry.executorId ||
          previous.catalogVersion !== catalogVersion
        ) {
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "dispatch.contract.unavailable",
            taskGoalId: goal.taskGoalId,
            executorId: catalogEntry.executorId,
            catalogVersion,
            tickId: input.tickId,
            code: contractReadiness.code,
            reason: contractReadiness.reason,
          });
        }
        continue;
      }
      const contractWait = input.session.taskGoalContractWaits?.get(goal.taskGoalId);
      if (contractWait) {
        input.session.taskGoalContractWaits?.delete(goal.taskGoalId);
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "dispatch.contract.recovered",
          taskGoalId: goal.taskGoalId,
          executorId: catalogEntry.executorId,
          catalogVersion: runtime.catalog.version(),
          tickId: input.tickId,
        });
      }
      const plan = compileTaskGoalDispatchPlan({
        catalogEntry,
        taskGoal: goal,
        snapshot: input.snapshot,
        approvalPolicy: "explicit_contract_only",
      });
      this.#appendTaskGoalRuntimeEvent(runtime, {
        type: "dispatch.plan.created",
        taskGoalId: goal.taskGoalId,
        dispatchPlan: plan,
      });
      if (plan.approvalRequired && !runtime.isApprovalGranted(goal.taskGoalId)) {
        runtime.requestTaskGoalApproval({
          taskGoal: goal,
          tickId: input.tickId,
          reason: `executor contract ${plan.contractId ?? plan.commandExecutorId ?? plan.executorId} requires approval`,
        });
        continue;
      }

      const command = commandFromDispatchPlan(plan);
      const lockResourceIds = resourceLockIdsForDispatchPlan(plan);
      if (lockResourceIds.some((resourceId) => locks.isLocked(resourceId))) {
        // Another action in this tick or an earlier in-flight action owns the
        // executor/target. Retain validation so it can be admitted when the
        // resource is released instead of turning normal contention into a replan.
        continue;
      }
      runtime.transitionTaskGoal({
        taskGoalId: goal.taskGoalId,
        target: "dispatch_planned",
        tickId: input.tickId,
        reason: "TaskGoal active mode planning dispatch",
      });
      const created = ledger.createPlanned({
        commandId: command.commandId,
        plan,
        tickId: input.tickId,
      });
      if (!created.created) {
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "dispatch.command.deduplicated",
          taskGoalId: goal.taskGoalId,
          commandId: created.entry.commandId,
          semanticKey: created.entry.semanticKey,
        });
        this.#alignTaskGoalStateWithLedger(runtime, goal.taskGoalId, created.entry, input.tickId);
        continue;
      }
      this.#appendTaskGoalRuntimeEvent(runtime, {
        type: "dispatch.command.created",
        taskGoalId: goal.taskGoalId,
        commandId: command.commandId,
        ledgerEntry: created.entry,
      });

      const lockResult = locks.acquire({
        resourceIds: lockResourceIds,
        commandId: command.commandId,
        taskGoalId: goal.taskGoalId,
        targetRefs: plan.targetRefs,
        tickId: input.tickId,
      });
      if (!lockResult.ok) {
        const outcome: PlatformOutcome = {
          outcomeId: `outcome_${command.commandId}_${input.tickId}`,
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          result: "replan_required",
          reason: `resource lock conflict: ${lockResult.conflicts.map((conflict) => conflict.resourceId).join(", ")}`,
          evidenceRefs: lockResult.conflicts.map((conflict) => conflict.lockId),
          nextAction: "replan",
          evaluatedAtTick: input.tickId,
        };
        ledger.recordOutcome(command.commandId, outcome);
        this.#applyAggregatedTaskGoalOutcome({
          runtime,
          ledger,
          taskGoalId: goal.taskGoalId,
          tickId: input.tickId,
        });
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "dispatch.command.outcome",
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          outcome,
        });
        this.#projectTaskGoalRuntimeState(input.session);
        continue;
      }
      for (const lock of lockResult.locks) {
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "resource.lock.changed",
          lock,
          reason: "dispatch resources locked",
        });
      }

      const locked = ledger.recordResourcesLocked(
        command.commandId,
        lockResult.locks.map((lock) => lock.resourceId),
        input.tickId,
      );
      if (locked) {
        this.#writeTaskGoalCommandLedger(input.session, locked);
      }
      runtime.transitionTaskGoal({
        taskGoalId: goal.taskGoalId,
        target: "ready_to_dispatch",
        tickId: input.tickId,
        reason: "resources locked for dispatch",
      });
      const dispatching = ledger.recordDispatchAttempt(command.commandId, input.tickId);
      if (dispatching) {
        this.#writeTaskGoalCommandLedger(input.session, dispatching);
      }
      runtime.transitionTaskGoal({
        taskGoalId: goal.taskGoalId,
        target: "waiting_engine_ack",
        tickId: input.tickId,
        reason: "command dispatched to control plane",
      });

      let result: BatchDispatchResponse["results"][number] | undefined;
      let resultCount = 0;
      if (
        this.#controlPlane.validateAgentCommand &&
        this.#controlPlane.submitAgentCommand
      ) {
        const agentCommand = agentCommandFromDispatchPlan(plan);
        this.#writeTaskGoalRuntimeAudit({
          type: "dispatch.command.payload",
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          dispatchPlanId: plan.dispatchPlanId,
          command: agentCommand,
        });
        let validation;
        try {
          validation = await this.#controlPlane.validateAgentCommand(agentCommand);
          this.#writeTaskGoalRuntimeAudit({
            type: "dispatch.command.validation",
            taskGoalId: goal.taskGoalId,
            commandId: command.commandId,
            validation,
          });
        } catch (error) {
          const validationError = {
            code: typeof error === "object" && error && "code" in error
              ? String(error.code)
              : "COMMAND_VALIDATION_FAILED",
            message: error instanceof Error ? error.message : String(error),
          };
          this.#writeTaskGoalRuntimeAudit({
            type: "dispatch.command.validation_failed",
            taskGoalId: goal.taskGoalId,
            commandId: command.commandId,
            error: validationError,
          });
          result = {
            commandId: command.commandId,
            status: "REJECTED",
            handledBy: "FactionCommandGuard",
            policy: { allowed: false },
            errors: [validationError],
          };
        }
        if (validation && !validation.valid) {
          result = {
            commandId: command.commandId,
            status: "REJECTED",
            handledBy: validation.dispatchPlan?.adapter ?? "AgentCommandClient",
            policy: { allowed: false },
            errors: validation.errors,
          };
        } else if (validation) {
          const submitted = await this.#controlPlane.submitAgentCommand({
            ...agentCommand,
            contractId: validation.contractId ?? agentCommand.contractId,
            contractDigest: validation.contractDigest ?? agentCommand.contractDigest,
            // Validation output is diagnostic. Submit the original semantic
            // request so the engine resolves live values atomically with the
            // actual action dispatch.
            params: agentCommand.params,
          });
          this.#writeTaskGoalRuntimeAudit({
            type: "dispatch.command.submitted",
            taskGoalId: goal.taskGoalId,
            commandId: command.commandId,
            requestParams: validation.requestParams ?? agentCommand.params,
            resolvedParams: validation.resolvedParams,
            executionParams: validation.executionParams ?? validation.normalizedParams,
            normalizedParams: validation.normalizedParams,
            orderedParams: validation.orderedParams,
            response: submitted,
          });
          result = {
            commandId: submitted.commandId,
            status: submitted.state,
            handledBy: submitted.dispatchPlan?.adapter ?? "AgentCommandClient",
            policy: { allowed: submitted.accepted },
            errors: submitted.errors,
          };
        }
        resultCount = 1;
      } else {
        const request: BatchDispatchRequest = {
          recordSig: input.session.recordSig,
          sessionId: input.snapshot.sessionId,
          tickId: input.tickId,
          planId: plan.dispatchPlanId,
          commands: [command],
        };
        const response = await this.#controlPlane.dispatchBatch(request);
        this.#writeTaskGoalRuntimeAudit({
          type: "dispatch.command.batch_response",
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          request,
          response,
        });
        result = response.results.find((entry) => entry.commandId === command.commandId);
        resultCount = response.results.length;
      }
      const terminalOutcome = result && !isPhysicalLaunchAction(plan.actionKeyword)
        ? platformOutcomeFromAgentCommandState({
            commandId: command.commandId,
            plan,
            state: result.status,
            tickId: input.tickId,
          })
        : undefined;
      const accepted = result ? this.#dispatchStatusAccepted(result.status) : false;
      const ackAccepted = accepted ||
        String(result?.status ?? "").toLowerCase() === "timeout";
      const acked = ledger.recordAck(
        command.commandId,
        {
          status: ackAccepted ? "accepted" : "rejected",
          rawStatus: String(result?.status ?? "missing_dispatch_result"),
          handledBy: result?.handledBy,
          errors: result?.errors,
        },
        input.tickId,
      );
      this.#appendTaskGoalRuntimeEvent(runtime, {
        type: "dispatch.command.ack",
        taskGoalId: goal.taskGoalId,
        commandId: command.commandId,
        status: String(result?.status ?? "missing_dispatch_result"),
        ledgerEntry: acked,
      });
      if (acked) {
        this.#writeTaskGoalCommandLedger(input.session, acked);
      }
      if (terminalOutcome) {
        const updated = ledger.recordOutcome(command.commandId, terminalOutcome);
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "dispatch.command.outcome",
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          outcome: terminalOutcome,
        });
        if (updated) {
          this.#writeTaskGoalCommandLedger(input.session, updated);
        }
        this.#applyAggregatedTaskGoalOutcome({
          runtime,
          ledger,
          taskGoalId: goal.taskGoalId,
          tickId: input.tickId,
        });
        for (const lock of locks.releaseByCommand(
          command.commandId,
          input.tickId,
          `outcome:${terminalOutcome.result}`,
        )) {
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "resource.lock.changed",
            lock,
            reason: lock.releaseReason ?? `outcome:${terminalOutcome.result}`,
          });
        }
      } else if (accepted) {
        const launchConfirmationRequired = isPhysicalLaunchAction(plan.actionKeyword);
        runtime.transitionTaskGoal({
          taskGoalId: goal.taskGoalId,
          target: launchConfirmationRequired
            ? "waiting_launch_confirmation"
            : "waiting_engine_feedback",
          tickId: input.tickId,
          reason: launchConfirmationRequired
            ? "engine accepted command ACK; waiting for authoritative launch confirmation"
            : "engine accepted command ACK; waiting for feedback",
        });
      } else {
        for (const lock of locks.releaseByCommand(command.commandId, input.tickId, "dispatch_rejected")) {
          this.#appendTaskGoalRuntimeEvent(runtime, {
            type: "resource.lock.changed",
            lock,
            reason: "dispatch rejected",
          });
        }
        const outcome: PlatformOutcome = {
          outcomeId: `outcome_${command.commandId}_${input.tickId}`,
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          result: "replan_required",
          reason: `dispatch rejected: ${String(result?.status ?? "missing_dispatch_result")}`,
          evidenceRefs: [command.commandId],
          nextAction: "replan",
          evaluatedAtTick: input.tickId,
        };
        const updated = ledger.recordOutcome(command.commandId, outcome);
        this.#appendTaskGoalRuntimeEvent(runtime, {
          type: "dispatch.command.outcome",
          taskGoalId: goal.taskGoalId,
          commandId: command.commandId,
          outcome,
        });
        if (updated) {
          this.#writeTaskGoalCommandLedger(input.session, updated);
        }
        this.#applyAggregatedTaskGoalOutcome({
          runtime,
          ledger,
          taskGoalId: goal.taskGoalId,
          tickId: input.tickId,
        });
      }
      if (resultCount > 0) {
        input.session.lastDispatch = new Date().toISOString();
      }
    }
  }

  #engineFeedbackFromSnapshot(snapshot: RuntimeSnapshot, tickId: number): EngineFeedback[] {
    return snapshot.recentEvents.map((event, index) => {
      const eventId = this.#stringValue(event.eventId ?? event.id) ??
        `feedback_${snapshot.recordSig}_${tickId}_${index}`;
      const eventRecord = this.#objectRecord(event);
      const payload = {
        ...this.#objectRecord(eventRecord.payload),
        ...eventRecord,
      };
      return {
        feedbackId: eventId,
        commandId: this.#stringValue(
          event.commandId ?? event.effectCommandId ?? payload.commandId ?? payload.effectCommandId,
        ),
        type: this.#stringValue(event.type ?? event.eventType ?? event.event_type) ?? "engine_event",
        snapshotRef: snapshot.snapshotRef,
        eventCursor: eventId,
        payload,
        simTime: this.#numberValue(event.simTime) ?? snapshot.simTime,
        receivedAtTick: tickId,
      };
    });
  }

  #feedbackMatchesCommand(
    feedback: EngineFeedback,
    entry: TaskGoalCommandLedgerEntry,
  ): boolean {
    return feedbackMatchesLedgerEntry(feedback, entry);
  }

  #feedbackConfirmsPhysicalLaunch(feedback: EngineFeedback): boolean {
    if (feedback.type.trim().toLowerCase() === "launch_started") return true;
    const evidence = this.#objectRecord(feedback.payload.evidence);
    return this.#stringValue(evidence.kind)?.toLowerCase() === "launch_started";
  }

  #feedbackErrorCode(feedback: EngineFeedback): string | undefined {
    const error = this.#objectRecord(feedback.payload.error);
    return this.#stringValue(error.code)?.toLowerCase();
  }

  #applyAggregatedTaskGoalOutcome(input: {
    runtime: TaskGoalRuntime;
    ledger: CommandLedger;
    taskGoalId: string;
    tickId: number;
  }): void {
    const outcome = aggregateTaskGoalOutcome(
      input.ledger.list().filter((entry) => entry.taskGoalId === input.taskGoalId),
    );
    if (!outcome) return;
    this.#applyTaskGoalOutcome({ runtime: input.runtime, outcome, tickId: input.tickId });
  }

  #applyTaskGoalOutcome(input: {
    runtime: TaskGoalRuntime;
    outcome: PlatformOutcome;
    tickId: number;
  }): void {
    const target =
      input.outcome.result === "succeeded"
        ? "succeeded"
        : input.outcome.result === "failed"
          ? "failed"
          : input.outcome.result === "manual_required"
            ? "manual_required"
            : "replan_required";
    input.runtime.transitionTaskGoal({
      taskGoalId: input.outcome.taskGoalId,
      target,
      tickId: input.tickId,
      reason: input.outcome.reason,
    });
    if (target === "manual_required") {
      const goal = input.runtime.graph.get(input.outcome.taskGoalId);
      if (goal) {
        input.runtime.requestTaskGoalApproval({
          taskGoal: goal,
          tickId: input.tickId,
          reason: input.outcome.reason,
          approvalType: "conflict_unresolved",
        });
      }
    }
  }

  #taskGoalRequiresManualReview(runtime: TaskGoalRuntime, goal: TaskGoal): boolean {
    const agent = runtime.contracts.find((candidate) => candidate.agentId === goal.ownerAgentId);
    const review = agent?.requiresReviewFor ?? [];
    if (review.some((entry) => entry === "*" || entry === "all" || entry === "conflict_unresolved")) {
      return true;
    }
    const approved = runtime.approvals().find((entry) =>
      entry.taskGoalId === goal.taskGoalId && entry.status === "approved"
    );
    if (approved?.approvalType === "high_risk_executor") return true;
    const executor = runtime.catalog.get(goal.executorId);
    return executor?.contract?.requiresApproval === true;
  }

  #alignTaskGoalStateWithLedger(
    runtime: TaskGoalRuntime,
    taskGoalId: string,
    entry: TaskGoalCommandLedgerEntry,
    tickId: number,
  ): void {
    if (entry.status === "waiting_launch_confirmation") {
      runtime.transitionTaskGoal({
        taskGoalId,
        target: "waiting_launch_confirmation",
        tickId,
        reason: `duplicate semantic key already waiting for launch confirmation: ${entry.commandId}`,
      });
    } else if (entry.status === "waiting_projectile_outcome") {
      runtime.transitionTaskGoal({
        taskGoalId,
        target: "waiting_projectile_outcome",
        tickId,
        reason: `duplicate semantic key already has a projectile in flight: ${entry.commandId}`,
      });
    } else if (entry.status === "waiting_feedback" || entry.status === "feedback_received") {
      runtime.transitionTaskGoal({
        taskGoalId,
        target: "waiting_engine_feedback",
        tickId,
        reason: `duplicate semantic key already waiting for feedback: ${entry.commandId}`,
      });
    }
  }

  #taskGoalDependenciesSucceeded(runtime: TaskGoalRuntime, goal: TaskGoal): boolean {
    return goal.dependsOn.every((depId) => runtime.graph.get(depId)?.state === "succeeded");
  }


  #dispatchStatusAccepted(status: unknown): boolean {
    return ["accepted", "applied", "ok", "success", "succeeded", "dynamics_accepted", "launch_started", "running", "projectile_terminal", "target_effect"].includes(
      String(status ?? "").toLowerCase(),
    );
  }

  #projectTaskGoalRuntimeState(session: SessionState): void {
    const ledger = session.taskGoalCommandLedger;
    const locks = session.taskGoalResourceLocks;
    if (!ledger || !locks) return;
    for (const entry of ledger.list()) {
      this.#writeTaskGoalCommandLedger(session, entry);
    }
    for (const lock of locks.list()) {
      session.blackboard.write(
        "resourceLocks",
        lock.lockId,
        lock,
        { agentId: "runtime-manager" },
      );
    }
  }

  #writeTaskGoalCommandLedger(session: SessionState, entry: TaskGoalCommandLedgerEntry): void {
    session.blackboard.write(
      "commandLedger",
      entry.commandId,
      entry,
      { agentId: "runtime-manager" },
    );
    if (entry.outcome) {
      session.blackboard.write(
        "platformOutcomes",
        entry.outcome.outcomeId,
        entry.outcome,
        { agentId: "runtime-manager" },
      );
    }
  }

  #appendTaskGoalRuntimeEvent(
    runtime: TaskGoalRuntime,
    event: SessionJournalEvent,
  ): void {
    runtime.journal.append(event);
    void this.#audit.write({
      ts: new Date().toISOString(),
      kind: "task_goal_runtime",
      ...event,
    }).catch(() => undefined);
  }

  #writeTaskGoalRuntimeAudit(event: Record<string, unknown>): void {
    void this.#audit.write({
      ts: new Date().toISOString(),
      kind: "task_goal_runtime",
      ...event,
    }).catch(() => undefined);
  }

  #taskGoalRuntimeProjection(session: SessionState) {
    const base = session.taskGoalRuntime?.state() ?? {
      enabled: false,
      mode: "disabled",
      decisionIntervalTicks: 0,
      contractCount: 0,
      globalGoalCount: 0,
      taskGoalCount: 0,
      activeTaskGoalCount: 0,
      executingTaskGoalCount: 0,
      planningRequiredTaskGoalCount: 0,
      waitingMilestoneCount: 0,
      catalogVersion: "uninitialized",
      catalogHealth: {
        source: "uninitialized" as const,
        degraded: false,
      },
      executors: [],
      graphRevision: 0,
      eventRouter: {
        enabled: false,
        seenEventCount: 0,
        dedupeKeyCount: 0,
      },
      journalEventCount: 0,
      approvals: [],
      globalGoals: [],
      taskGoals: [],
    };
    const commandLedger = session.taskGoalCommandLedger?.list() ?? [];
    const resourceLocks = session.taskGoalResourceLocks?.list() ?? [];
    const platformOutcomes = commandLedger
      .map((entry) => entry.outcome)
      .filter((outcome): outcome is PlatformOutcome => Boolean(outcome));
    const engineFeedbackRefs = commandLedger.flatMap((entry) => entry.feedbackRefs);
    const taskGoals = base.taskGoals.map((taskGoal) => {
      const command = [...commandLedger]
        .reverse()
        .find((entry) => entry.taskGoalId === taskGoal.taskGoalId);
      const catalogEntry = session.taskGoalRuntime?.catalog.get(taskGoal.executorId);
      const adapter = catalogEntry?.contract
        ? catalogEntry.contract.dispatch.kind === "legacy_poi_cmd" ||
          catalogEntry.contract.invocation.kind === "script_only"
          ? "LegacyPoiCmdAdapter"
          : "AgentDirectAdapter"
        : undefined;
      return {
        ...taskGoal,
        contractId: catalogEntry?.contractId ?? catalogEntry?.contractRef,
        commandId: command?.commandId,
        dispatchState: taskGoal.state,
        lastCommandState: command?.ack?.rawStatus,
        dispatchAdapter: adapter,
        dispatchIssue: session.taskGoalContractWaits?.get(taskGoal.taskGoalId),
        attemptSummary: summarizeTaskGoalAttempts(
          commandLedger.filter((entry) => entry.taskGoalId === taskGoal.taskGoalId),
        ),
      };
    });
    return {
      ...base,
      taskGoals,
      commandLedger,
      resourceLocks,
      engineFeedbackRefs,
      platformOutcomes,
      projections: {
        commandLedgerCount: commandLedger.length,
        activeCommandCount: commandLedger.filter((entry) =>
          !session.taskGoalCommandLedger?.isTerminal(entry.status)
        ).length,
        activeResourceLockCount: resourceLocks.filter((lock) => lock.status === "active").length,
        platformOutcomeCount: platformOutcomes.length,
        executorCatalogVersion: base.catalogVersion,
      },
    };
  }

  #eventCursor(snapshot: RuntimeSnapshot): string | undefined {
    const last = snapshot.recentEvents.at(-1);
    const id = last?.eventId ?? last?.id;
    return typeof id === "string" && id.length > 0 ? id : undefined;
  }

  #taskGoalWorldStateSummary(
    snapshot: RuntimeSnapshot,
    runtime?: TaskGoalRuntime,
  ): Record<string, unknown> {
    const priorityTargetIds = runtime?.graph.list({ state: ["validating"] })
      .map((goal) => {
        const stageGate = goal.successCriteria.stageGate;
        if (!stageGate || typeof stageGate !== "object" || Array.isArray(stageGate)) return undefined;
        const targetId = (stageGate as Record<string, unknown>).targetId;
        return typeof targetId === "string" ? targetId : undefined;
      })
      .filter((targetId): targetId is string => Boolean(targetId)) ?? [];
    return buildTaskGoalWorldStateSummary(snapshot, { priorityTargetIds });
  }

  #taskGoalRecentEvents(snapshot: RuntimeSnapshot): Array<Record<string, unknown>> {
    return compactTaskGoalRecentEvents(snapshot.recentEvents.slice(-20));
  }

  #taskGoalSessionMemory(
    session: SessionState,
    snapshot: RuntimeSnapshot,
  ): string {
    const activeTodos = session.blackboard.readTodoRegion()
      .filter((todo) => activeTodoStates().has(todo.state));
    return JSON.stringify({
      tickId: session.tickId,
      simTime: snapshot.simTime,
      recentEvents: snapshot.recentEvents.slice(-5).map((event) => ({
        eventId: event.eventId ?? event.id,
        type: event.type ?? event.eventType,
      })),
      activeTodos: activeTodos.slice(0, 8).map((todo) => ({
        todoId: todo.todoId,
        goalId: todo.goalId,
        state: todo.state,
        executorId: todo.executorId,
      })),
    });
  }

  #pickSummaryFields(
    value: Record<string, unknown>,
    keys: string[],
  ): Record<string, unknown> {
    return Object.fromEntries(
      keys
        .filter((key) => value[key] !== undefined)
        .map((key) => [key, value[key]]),
    );
  }

  #pickDefined(value: Record<string, unknown>): Record<string, unknown> {
    return Object.fromEntries(
      Object.entries(value).filter(([, entry]) => entry !== undefined),
    );
  }

  async #runTodoPrompt(
    prompt: TodoPromptMessage,
    context: { phase: "init" | "cycle"; recordSig: string; tickId: number },
  ): Promise<string> {
    if (this.#config.llm.provider === "mock") {
      return context.phase === "init" ? '{"todos":[]}' : '{"ops":[]}';
    }
    const apiKey = this.#config.llm.apiKey ?? process.env[this.#config.llm.apiKeyEnv];
    if (!apiKey) {
      throw new Error(`missing api key for llm provider; expected ${this.#config.llm.apiKeyEnv}`);
    }
    const model = this.#config.models.defaults.planner;
    const startedAt = Date.now();
    const traceId = `todo:${context.recordSig}:${context.tickId}:${context.phase}:${startedAt}`;
    if (this.#llmProvider instanceof OpenAiCompatibleLlmProvider) {
      const envelope = buildManualPromptEnvelope({
        workspaceId: context.recordSig,
        recordSig: context.recordSig,
        agentId: "todo-scheduler",
        stage: "todo",
        model,
        temperature: this.#config.llm.temperature,
        stableSections: [
          {
            title: "Todo系统",
            content: prompt.system,
          },
        ],
        dynamicPayload: prompt.user,
        outputSchemaHint: outputSchemaHintForStage("todo"),
      });
      const { content, payload } = await this.#llmProvider.runPromptEnvelope(envelope, {
        abortSignal: AbortSignal.timeout(60000),
        startedAt,
        debugContext: {
          roundId: traceId,
          traceId,
          kind: "todo_decision",
          recordSig: context.recordSig,
          agentId: "todo-scheduler",
          tickId: context.tickId,
        },
      });
      void writeLlmDebugEntry({
        traceId,
        stage: "response_full",
        kind: "todo_decision",
        recordSig: context.recordSig,
        agentId: "todo-scheduler",
        model,
        tickId: context.tickId,
        payload: {
          phase: context.phase,
          durationMs: Date.now() - startedAt,
          content,
          usage: payload.usage ?? null,
          cacheKey: envelope.cacheKey,
          stablePrefixHash: envelope.stablePrefixHash,
          dynamicPayloadHash: envelope.dynamicPayloadHash,
        },
      }).catch((error) => {
        this.#logger.debug({ err: error, traceId }, "failed to write todo llm response debug log");
      });
      return content;
    }
    const requestBody = {
      model,
      temperature: this.#config.llm.temperature,
      response_format: { type: "json_object" },
      messages: [
        { role: "system", content: prompt.system },
        { role: "user", content: prompt.user },
      ],
    };
    const response = await fetch(`${this.#config.llm.baseUrl.replace(/\/$/, "")}/chat/completions`, {
      method: "POST",
      headers: {
        "content-type": "application/json",
        authorization: `Bearer ${apiKey}`,
      },
      body: JSON.stringify(requestBody),
      signal: AbortSignal.timeout(60000),
    });
    if (!response.ok) {
      const body = await response.text().catch(() => "");
      throw new Error(`todo llm request failed: ${response.status}${body ? ` ${body.slice(0, 400)}` : ""}`);
    }
    const payload = (await response.json()) as {
      choices?: Array<{ message?: { content?: string } }>;
      usage?: Record<string, unknown>;
    };
    const content = payload.choices?.[0]?.message?.content;
    if (!content) {
      throw new Error("todo llm returned an empty completion");
    }
    void writeLlmDebugEntry({
      traceId,
      stage: "response_full",
      kind: "todo_decision",
      recordSig: context.recordSig,
      agentId: "todo-scheduler",
      model,
      tickId: context.tickId,
      payload: {
        phase: context.phase,
        durationMs: Date.now() - startedAt,
        content,
        usage: payload.usage ?? null,
      },
    }).catch((error) => {
      this.#logger.debug({ err: error, traceId }, "failed to write todo llm response debug log");
    });
    return content;
  }

  async #dispatchTodoOutput(input: {
    scenario: LoadedScenario;
    session: SessionState;
    todo: TodoItem;
    output: FastExecutorOutput;
    cycleInput: {
      recordSig: string;
      tickId: number;
      snapshot: RuntimeSnapshot | undefined;
    };
  }): Promise<{
    accepted: boolean;
    commandIds: string[];
    error?: string;
    executionCommands?: Array<Record<string, unknown>>;
  }> {
    const snapshot = input.cycleInput.snapshot;
    if (!snapshot) {
      return {
        accepted: false,
        commandIds: [],
        error: "missing snapshot",
      };
    }

    const originalCommandIds = input.output.reviewDecision.approvedCommands.map(
      (command) => command.commandId,
    );
    const finalizeInput = {
      recordSig: input.session.recordSig,
      tickId: input.cycleInput.tickId,
      workflow: input.session.workflow,
      snapshot,
      proposals: input.output.proposals,
      rawReviewDecision: input.output.reviewDecision,
      scenario: input.scenario,
      logLabel: "todo",
      stageDesignator: "todo_",
      extraEventPayload: {
        architecture: input.session.decisionStrategy.name,
        lane: "todo",
        todoId: input.todo.todoId,
        goalId: input.todo.goalId,
        executorId: input.todo.executorId,
      },
      controlPlaneTrace: {
        backend: "gaeactor-cli",
        architecture: input.session.decisionStrategy.name,
        lane: "todo",
        todoId: input.todo.todoId,
      },
      commandNameFn: (command: Record<string, unknown>) =>
        String((command.payload as Record<string, unknown> | undefined)?.action ?? command.name ?? ""),
      commandLedger: input.session.commandLedger,
      commandIdToLedgerKey: input.session.commandIdToLedgerKey,
      tickHistory: input.session.tickHistory,
      lastDispatch: input.session.lastDispatch,
      pushEvent: (
        eventId: string,
        type: string,
        tickId: number,
        simTime: number,
        payload: Record<string, unknown>,
      ) => {
        this.#pushSessionEvent(input.session, {
          eventId: `${eventId}_${input.todo.todoId}`,
          type,
          recordSig: input.session.recordSig,
          tickId,
          simTime,
          source: { subsystem: "runtime-agent" },
          payload,
        });
      },
      blackboard: input.session.blackboard,
      recordTickHistory: false,
    };

    const dispatchResult = await this.#tickFinalizer.finalize(finalizeInput);
    input.session.lastDispatch = finalizeInput.lastDispatch;
    if (originalCommandIds.length > 0 && dispatchResult.results.length === 0) {
      return {
        accepted: false,
        commandIds: originalCommandIds,
        error: "no commands dispatched after runtime command gate",
      };
    }
    const commandIds =
      dispatchResult.results.length > 0
        ? dispatchResult.results.map((result) => String(result.commandId))
        : originalCommandIds;
    const rejected = dispatchResult.results.find((result) => {
      const status = String(result.status ?? "").toLowerCase();
      return !["accepted", "applied", "ok", "success", "succeeded"].includes(status);
    });

    return {
      accepted: !rejected,
      commandIds,
      executionCommands: this.#executionCommandsFromDispatchResults(dispatchResult.results),
      error: rejected
        ? `dispatch rejected ${rejected.commandId}: ${String(rejected.status ?? "unknown")}`
        : undefined,
    };
  }

  #executionCommandsFromDispatchResults(
    results: BatchDispatchResponse["results"],
  ): Array<Record<string, unknown>> {
    return results.flatMap((result) => {
      const executionCommand = this.#objectRecord(result.executionCommand);
      if (Object.keys(executionCommand).length === 0) return [];
      return [
        this.#dropUndefined({
          commandId: result.commandId,
          status: result.status,
          handledBy: result.handledBy,
          ...executionCommand,
        }),
      ];
    });
  }

  #maybeStartSlowDecision(input: {
    scenario: LoadedScenario;
    session: SessionState;
    snapshot: RuntimeSnapshot;
    recordSig: string;
    tickId: number;
  }) {
    const slowConfig = input.scenario.runtime.slowDecision;
    if (!slowConfig?.enabled || this.#config.llm.provider === "mock") {
      return;
    }
    if (input.session.decisionPhase !== "deciding") {
      return;
    }
    if (slowConfig.todoEnabled && input.session.todoSchedulerActive) {
      return;
    }
    if (input.session.slowDecisionPromise) {
      return;
    }

    const now = Date.now();
    if (input.session.slowDecisionBackoffUntilMs && now < input.session.slowDecisionBackoffUntilMs) {
      return;
    }

    const minIntervalMs = slowConfig.minIntervalMs ?? 60000;
    if (this.#decisionLanePolicyEnabled(input.scenario)) {
      const laneDecision = decideLane({
        tickId: input.tickId,
        simTime: input.snapshot.simTime,
        snapshotChanged: false,
        hasNewEvents: this.#hasDecisionTriggerEvents(input.snapshot),
        hasFailedAcks: input.snapshot.commandAcks.some((ack) => isFailedOrRejectedAck(ack)),
        activePlanChanged: false,
        humanRequested: false,
        elapsedSinceLastSlowMs: input.session.slowDecisionLastStartedMs
          ? now - input.session.slowDecisionLastStartedMs
          : Number.POSITIVE_INFINITY,
        budgetState: {
          promptTokensThisTick: 0,
          completionTokensThisTick: 0,
          llmCallsThisTick: 0,
          promptTokensThisMinute: 0,
          llmCallsThisMinute: 0,
        },
        scenarioPolicy: {
          ...(input.scenario.runtime.llmPolicy as RuntimeLlmPolicy | undefined),
          minSlowIntervalMs: minIntervalMs,
        },
      });
      if (!laneDecision.runSlow) {
        void writeLlmDebugEntry({
          traceId: `slow-policy:${input.recordSig}:${input.tickId}`,
          stage: "slow_start",
          kind: "decision_lane_policy",
          recordSig: input.recordSig,
          agentId: "runtime-manager",
          model: this.#config.llm.provider,
          tickId: input.tickId,
          payload: laneDecision,
        }).catch((error) => {
          this.#logger.debug(
            { err: error, recordSig: input.recordSig, tickId: input.tickId },
            "failed to write decision lane policy debug log",
          );
        });
        return;
      }
    }
    if (
      input.session.slowDecisionLastStartedMs &&
      now - input.session.slowDecisionLastStartedMs < minIntervalMs
    ) {
      return;
    }

    const tickId = input.tickId;
    const maxRuntimeMs = slowConfig.maxRuntimeMs ?? 120000;
    const startedAtMs = now;
    const startedAt = new Date(startedAtMs).toISOString();
    const traceId = `slow:${input.recordSig}:${tickId}:${startedAtMs}`;
    const timeoutBackoffMs = slowConfig.timeoutBackoffMs ?? 120000;
    input.session.slowDecisionLastStartedMs = startedAtMs;
    input.session.slowDecision = {
      status: "running",
      tickId,
      startedAt,
      traceId,
      maxRuntimeMs,
      timeoutBackoffMs,
    };
    this.#logger.info(
      {
        traceId,
        recordSig: input.recordSig,
        tickId,
        maxRuntimeMs,
        minIntervalMs,
        timeoutBackoffMs,
        platformCount: input.snapshot.platforms.length,
        targetCount: input.snapshot.targets.length,
        trackCount: input.snapshot.tracks.length,
        llmProvider: this.#config.llm.provider,
      },
      "runtime hybrid slow decision started",
    );
    void writeLlmDebugEntry({
      traceId,
      stage: "slow_start",
      kind: "slow_decision",
      recordSig: input.recordSig,
      agentId: "runtime-manager",
      model: this.#config.llm.provider,
      tickId,
      payload: {
        maxRuntimeMs,
        minIntervalMs,
        timeoutBackoffMs,
        platformCount: input.snapshot.platforms.length,
        targetCount: input.snapshot.targets.length,
        trackCount: input.snapshot.tracks.length,
        eventCount: input.snapshot.recentEvents.length,
      },
    }).catch((error) => {
      this.#logger.debug({ err: error, traceId }, "failed to write slow decision debug log");
    });
    this.#pushDecisionEvent(input.session, {
      eventId: `evt_slow_decision_started_${input.recordSig}_${tickId}`,
      type: "slow_decision_started",
      tickId,
      simTime: input.snapshot.simTime,
      payload: {
        architecture: "hybrid",
        lane: "slow",
        maxRuntimeMs,
      },
    });

    let timedOut = false;
    const abortController = new AbortController();
    input.session.slowDecisionAbortController = abortController;
    let timeoutHandle: ReturnType<typeof setTimeout> | null = null;
    const work = (async () => {
      const proposals = await this.#agentExecutor.runProposalAgents({
        scenario: input.scenario,
        snapshot: input.snapshot,
        tickId,
        previousTicks: Array.from(input.session.tickHistory.values()),
        shouldContinue: () => input.session.status === "running" && !timedOut,
        abortSignal: abortController.signal,
        traceId,
      });
      if (input.session.status !== "running" || timedOut) {
        return { proposals, reviewDecision: null };
      }
      const reviewDecision = await this.#agentExecutor.runReviewerAgents({
        scenario: input.scenario,
        snapshot: input.snapshot,
        tickId,
        proposals,
        shouldContinue: () => input.session.status === "running" && !timedOut,
        abortSignal: abortController.signal,
        traceId,
      });
      return { proposals, reviewDecision };
    })();

    const timeout = new Promise<"timeout">((resolve) => {
      timeoutHandle = setTimeout(() => resolve("timeout"), maxRuntimeMs);
    });

    let background: Promise<void> | null = null;
    background = (async () => {
      try {
        const result = await Promise.race([work, timeout]);
        if (result === "timeout") {
          timedOut = true;
          abortController.abort();
          const backoffUntilMs = Date.now() + timeoutBackoffMs;
          const backoffUntil = new Date(backoffUntilMs).toISOString();
          input.session.slowDecisionBackoffUntilMs = backoffUntilMs;
          const completedAt = new Date().toISOString();
          input.session.slowDecision = {
            status: "timeout",
            tickId,
            startedAt,
            completedAt,
            durationMs: Date.now() - startedAtMs,
            error: `slow decision exceeded ${maxRuntimeMs}ms`,
            traceId,
            maxRuntimeMs,
            timeoutBackoffMs,
            backoffUntil,
          };
          this.#logger.warn(
            {
              traceId,
              recordSig: input.recordSig,
              tickId,
              maxRuntimeMs,
              timeoutBackoffMs,
              backoffUntil,
              durationMs: input.session.slowDecision.durationMs,
            },
            "runtime hybrid slow decision timed out",
          );
          void writeLlmDebugEntry({
            traceId,
            stage: "slow_timeout",
            kind: "slow_decision",
            recordSig: input.recordSig,
            agentId: "runtime-manager",
            model: this.#config.llm.provider,
            tickId,
            payload: {
              maxRuntimeMs,
              timeoutBackoffMs,
              backoffUntil,
              durationMs: input.session.slowDecision.durationMs,
              message: input.session.slowDecision.error,
            },
          }).catch((error) => {
            this.#logger.debug({ err: error, traceId }, "failed to write slow timeout debug log");
          });
          this.#pushDecisionEvent(input.session, {
            eventId: `evt_slow_decision_timeout_${input.recordSig}_${tickId}`,
            type: "slow_decision_timeout",
            tickId,
            simTime: input.snapshot.simTime,
            payload: input.session.slowDecision,
          });
          void work.catch((error) => {
            this.#logger.warn(
              { err: error, traceId, recordSig: input.recordSig, tickId },
              "timed-out slow decision finished with error",
            );
            void writeLlmDebugEntry({
              traceId,
              stage: "slow_detached_error",
              kind: "slow_decision",
              recordSig: input.recordSig,
              agentId: "runtime-manager",
              model: this.#config.llm.provider,
              tickId,
              payload: {
                message: error instanceof Error ? error.message : String(error),
              },
            }).catch((logError) => {
              this.#logger.debug(
                { err: logError, traceId },
                "failed to write detached slow decision debug log",
              );
            });
          });
          return;
        }

        if (timeoutHandle) {
          clearTimeout(timeoutHandle);
        }
        if (input.session.status !== "running" || timedOut) {
          return;
        }
        input.session.slowDecisionBackoffUntilMs = 0;
        const completedAt = new Date().toISOString();
        const durationMs = Date.now() - startedAtMs;
        input.session.slowDecision = {
          status: "completed",
          tickId,
          startedAt,
          completedAt,
          durationMs,
          proposalCount: result.proposals.length,
          approvedCommandCount: result.reviewDecision?.approvedCommands.length ?? 0,
          traceId,
          maxRuntimeMs,
          timeoutBackoffMs,
        };
        this.#recordSlowDecisionOutput({
          session: input.session,
          tickId,
          traceId,
          startedAt,
          completedAt,
          durationMs,
          result,
          maxRuntimeMs,
          timeoutBackoffMs,
        });
        this.#logger.info(
          {
            traceId,
            recordSig: input.recordSig,
            tickId,
            durationMs: input.session.slowDecision.durationMs,
            proposalCount: result.proposals.length,
            approvedCommandCount: result.reviewDecision?.approvedCommands.length ?? 0,
          },
          "runtime hybrid slow decision completed",
        );
        void writeLlmDebugEntry({
          traceId,
          stage: "slow_completed",
          kind: "slow_decision",
          recordSig: input.recordSig,
          agentId: "runtime-manager",
          model: this.#config.llm.provider,
          tickId,
          payload: {
            durationMs: input.session.slowDecision.durationMs,
            proposalCount: result.proposals.length,
            approvedCommandCount: result.reviewDecision?.approvedCommands.length ?? 0,
          },
        }).catch((error) => {
          this.#logger.debug({ err: error, traceId }, "failed to write slow completion debug log");
        });
        this.#pushDecisionEvent(input.session, {
          eventId: `evt_slow_decision_completed_${input.recordSig}_${tickId}`,
          type: "slow_decision_completed",
          tickId,
          simTime: input.snapshot.simTime,
          payload: input.session.slowDecision,
        });

        // MIR-162: apply plan patches from slow decision proposals
        if (result.reviewDecision && input.session.planReducer) {
          const patches = this.#extractPlanPatches(result.proposals);
          for (const patch of patches) {
            const applied = input.session.planReducer.applyPatch({
              patchId: `slow_${tickId}_${patch.authorAgentId ?? "unknown"}`,
              basePlanRevision: input.session.planReducer.activePlanRevision,
              baseSnapshotTick: tickId,
              authorAgentId: patch.authorAgentId ?? "slow-agent",
              reason: `慢决策Tick${tickId}计划修订: ${patch.reason ?? ""}`,
              // eslint-disable-next-line @typescript-eslint/no-explicit-any
              ops: (patch.ops ?? []) as any,
            });
            if (!applied.applied) {
              this.#logger.warn(
                { recordSig: input.recordSig, tickId, reason: applied.reason },
                "slow plan patch rejected",
              );
            }
          }
        }
      } catch (error) {
        if (timeoutHandle) {
          clearTimeout(timeoutHandle);
        }
        const errorBackoffUntilMs = Date.now() + timeoutBackoffMs;
        const errorBackoffUntil = new Date(errorBackoffUntilMs).toISOString();
        input.session.slowDecisionBackoffUntilMs = errorBackoffUntilMs;
        const completedAt = new Date().toISOString();
        input.session.slowDecision = {
          status: "error",
          tickId,
          startedAt,
          completedAt,
          durationMs: Date.now() - startedAtMs,
          error: (error as Error).message,
          traceId,
          maxRuntimeMs,
          timeoutBackoffMs,
          backoffUntil: errorBackoffUntil,
        };
        this.#logger.warn(
          {
            err: error,
            traceId,
            recordSig: input.recordSig,
            tickId,
            timeoutBackoffMs,
            backoffUntil: errorBackoffUntil,
          },
          "runtime hybrid slow decision failed",
        );
        void writeLlmDebugEntry({
          traceId,
          stage: "slow_error",
          kind: "slow_decision",
          recordSig: input.recordSig,
          agentId: "runtime-manager",
          model: this.#config.llm.provider,
          tickId,
          payload: {
            durationMs: input.session.slowDecision.durationMs,
            timeoutBackoffMs,
            backoffUntil: errorBackoffUntil,
            message: error instanceof Error ? error.message : String(error),
          },
        }).catch((logError) => {
          this.#logger.debug({ err: logError, traceId }, "failed to write slow error debug log");
        });
        this.#pushDecisionEvent(input.session, {
          eventId: `evt_slow_decision_error_${input.recordSig}_${tickId}`,
          type: "slow_decision_error",
          tickId,
          simTime: input.snapshot.simTime,
          payload: input.session.slowDecision,
        });
      } finally {
        if (timeoutHandle) {
          clearTimeout(timeoutHandle);
        }
        if (background && input.session.slowDecisionPromise === background) {
          input.session.slowDecisionPromise = null;
        }
        if (input.session.slowDecisionAbortController === abortController) {
          input.session.slowDecisionAbortController = null;
        }
      }
    })();

    input.session.slowDecisionPromise = background;
  }

  #decisionLanePolicyEnabled(scenario: LoadedScenario): boolean {
    const env = process.env.RUNTIME_AGENT_DECISION_LANE_POLICY_ENABLED;
    if (env !== undefined) {
      return env === "1" || env.toLowerCase() === "true";
    }
    return scenario.runtime.llmPolicy?.enabled === true;
  }

  #hasDecisionTriggerEvents(snapshot: RuntimeSnapshot): boolean {
    return snapshot.recentEvents.some((event) => {
      const eventType = String(event.eventType ?? event.type ?? event.kind ?? "");
      return eventType.length > 0 &&
        eventType !== "event_summary" &&
        eventType !== "command_ack";
    });
  }

  getSessionState(recordSig: string) {
    const session = this.#requireSession(recordSig);
    const scenario = this.#scenarios.get(recordSig);
    const displayedEvents = normalizeWorldEventDisplays(
      session.lastSnapshot ?? this.#emptyRuntimeSnapshot(recordSig),
      session.recentEvents.slice(0, 10),
      { scenario },
    );
    return {
      recordSig,
      status: session.status,
      tickId: session.tickId,
      tickHz: session.tickHz,
      decisionMode: session.decisionMode,
      decisionPhase: session.decisionPhase,
      simTime: session.lastSnapshot?.simTime ?? 0,
      activeAgents: session.activeAgents,
      lastDispatch: session.lastDispatch,
      health: session.health,
      cpReachable: session.cpReachable,
      controlPlaneRecovery: {
        status: session.cpReachable ? "connected" : "waiting_reconnect",
        consecutiveFailures: session.cpFailureCount,
        disconnectedAt: session.cpDisconnectedAt ?? null,
        nextRetryAt: session.cpNextRetryAt ?? null,
        retryDelayMs: session.cpRetryDelayMs,
        retainedTickId: session.tickId,
      },
      workflow: session.workflow,
      workspacePath: session.workspacePath,
      workspaceVersion: session.workspaceVersion,
      recentEvents: session.recentEvents.slice(0, 10).map((event, index) => ({
        ...event,
        display: displayedEvents.rawDisplays[index],
      })),
      worldEventState: displayedEvents.state,
      oodaEventState: session.oodaEventState,
      slowDecision: session.slowDecision ?? { status: "idle" },
      worldTick: {
        running: Boolean(session.tickPromise),
        lastTickId: session.tickId,
      },
      decisionCycle: {
        running: Boolean(session.decisionPromise),
        pendingTickId: session.pendingDecisionTickId ?? null,
        lastStartedTickId: session.lastDecisionStartedTickId ?? 0,
        lastCompletedTickId: session.lastDecisionCompletedTickId ?? 0,
      },
      taskGoalRuntime: this.#taskGoalRuntimeProjection(session),
      activePlanRevision: session.planReducer?.activePlanRevision ?? 1,
      architecture: {
        strategy: session.decisionStrategy.name,
        blackboardVersion: session.blackboard.globalVersion,
        messageCount: session.messageBus.delivered.length,
        agentPoolSize: session.agentPool.all().length,
        agentPoolActive: session.agentPool.getActive().length,
      },
    };
  }

  getBlackboardState(recordSig: string, region?: string) {
    const session = this.#requireSession(recordSig);
    const bb = session.blackboard;
    const regions = new Map<string, Array<Record<string, unknown>>>();

    if (region) {
      regions.set(region, Array.from(bb.readRegion(region).entries()).map(([k, e]) => ({
        key: k, value: e.value, version: e.version, writtenBy: e.writtenBy, writtenAtTick: e.writtenAtTick,
      })));
    } else {
      const allRegions = [
        "platforms",
        "targets",
        "tracks",
        "formations",
        "resourceState",
        "recentEvents",
        "commandAcks",
        "snapshot",
        "command",
        "commandLedger",
        "resourceLocks",
        "platformOutcomes",
        "slowDecision",
        "decisionTrace",
        "oodaEvents",
        "oodaState",
        "executors",
        "todo",
      ];
      for (const r of allRegions) {
        const entries = Array.from(bb.readRegion(r).entries()).map(([k, e]) => ({
          key: k, value: e.value, version: e.version,
          writtenBy: e.writtenBy, writtenAtTick: e.writtenAtTick,
        }));
        if (entries.length > 0) regions.set(r, entries);
      }
    }

    // Parse plan data: goals loaded from md, active policy, recent patches
    const plan = {
      revision: session.planReducer?.activePlanRevision ?? 1,
      goals: [] as Array<Record<string, unknown>>,
      policy: {} as Record<string, unknown>,
      recentPatches: [] as Array<Record<string, unknown>>,
    };
    const activePlanFact = bb.read("plan", "active");
    if (activePlanFact) {
      const pv = activePlanFact.value as Record<string, unknown>;
      if (pv?.policy) plan.policy = pv.policy as Record<string, unknown>;
      if (pv?.patchReason) plan.recentPatches.push({ reason: pv.patchReason, tickId: pv.lastUpdatedTick, ops: pv.patchOps });
    }
    const goalsFact = bb.read("plan", "goals");
    if (goalsFact) {
      const gv = goalsFact.value as Record<string, unknown>;
      const goals = Array.isArray(gv?.goals) ? gv.goals as Array<Record<string, unknown>> : [];
      plan.goals = goals.map((g: Record<string, unknown>) => ({
        id: g.id ?? g.type ?? "",
        type: g.type ?? g.id ?? "",
        state: g.state ?? "pending",
        title: g.title ?? g.description ?? g.id ?? g.type ?? "",
        policy: g.policy ?? {},
        phases: g.phases ?? [],
        source: "plan",
      }));
    }
    const goalIndexes = new Map(
      plan.goals.map((goal, index) => [String(goal.id ?? goal.type), index]),
    );
    for (const todo of bb.readTodoRegion()) {
      const state = this.#goalStateFromTodoState(todo.state);
      const projected = {
        source: "todo",
        todoId: todo.todoId,
        todoState: todo.state,
        executorId: todo.executorId,
        title: todo.title,
        blockedReason: todo.blockedReason ?? null,
        completedAtTick: todo.completedAtTick ?? null,
        lastCommandIds: todo.lastCommandIds ?? [],
      };
      const index = goalIndexes.get(todo.goalId);
      if (index === undefined) {
        goalIndexes.set(todo.goalId, plan.goals.length);
        plan.goals.push({
          id: todo.goalId,
          type: todo.goalId,
          state,
          policy: {},
          phases: [],
          ...projected,
        });
        continue;
      }
      plan.goals[index] = {
        ...plan.goals[index],
        state,
        ...projected,
      };
    }

    return {
      recordSig,
      globalVersion: bb.globalVersion,
      entryCount: regions.size > 0 ? Array.from(regions.values()).reduce((s, e) => s + e.length, 0) : 0,
      regions: Object.fromEntries(regions),
      plan,
    };
  }

  #todoSummaryWithDisplay(
    recordSig: string,
    executorState?: ExecutorState,
  ): TodoSummaryWithDisplay {
    const session = this.#requireSession(recordSig);
    const scenario = this.#requireScenario(recordSig);
    const items = session.blackboard.readTodoRegion();
    const resolvedExecutorState = executorState ?? this.getExecutorState(recordSig);
    const taskGoalState = session.taskGoalRuntime?.state();
    const display = buildTodoDisplayProjection({
      todos: items,
      taskGoals: taskGoalState?.taskGoals ?? [],
      commandLedger: session.taskGoalCommandLedger?.list() ?? [],
      executorMappings: resolvedExecutorState.todoMappings,
      executors: resolvedExecutorState.executors,
      snapshot: session.lastSnapshot,
      scenario,
    });
    const count = (state: TodoState) =>
      items.filter((todo) => todo.state === state).length;
    return {
      recordSig,
      total: items.length,
      pending: count("pending"),
      assigned: count("assigned"),
      inProgress: count("in_progress"),
      completed: count("completed"),
      blocked: count("blocked"),
      cancelled: count("cancelled"),
      items,
      activeItems: items.filter((todo) => activeTodoStates().has(todo.state)),
      displayItems: display.items,
    };
  }

  getTodoState(recordSig: string): TodoSummaryWithDisplay {
    return this.#todoSummaryWithDisplay(recordSig);
  }

  getTaskGoalState(recordSig: string) {
    const session = this.#requireSession(recordSig);
    return {
      recordSig,
      ...this.#taskGoalRuntimeProjection(session),
    };
  }

  getTaskGoalDecisionFlow(recordSig: string, limit = 20) {
    const session = this.#requireSession(recordSig);
    const runtime = session.taskGoalRuntime;
    if (!runtime) return { recordSig, runs: [], patchEvents: [], goalEvents: [] };
    const events = runtime.journal.events();
    const runs = events.filter(event => event.type === "agent.run.completed")
      .map(event => event.record).slice(-Math.max(1, limit)).reverse();
    const ids = new Set(runs.map(run => run.agentRunId));
    const patchEvents = events.filter(event =>
      "agentRunId" in event && typeof event.agentRunId === "string" && ids.has(event.agentRunId) &&
      (event.type.startsWith("task_goal.patch.") || event.type.startsWith("plan.commit.")));
    const goalEvents = events.filter(event => event.type === "task_goal.state.changed" &&
      ids.has(event.after.sourceAgentRunId));
    const planningRuns = runs.filter(run => run.output.planning);
    const committed = patchEvents.filter(event => event.type === "plan.commit.succeeded").length;
    const rejected = patchEvents.filter(event => event.type === "plan.commit.rejected").length;
    const firstPass = planningRuns.filter(run =>
      run.output.planning?.status === "compiled" && (run.output.planning.repairAttempts ?? 0) === 0
    ).length;
    const repaired = planningRuns.filter(run =>
      run.output.planning?.status === "compiled" && (run.output.planning.repairAttempts ?? 0) > 0
    ).length;
    return {
      recordSig,
      runs,
      patchEvents,
      goalEvents,
      planningMetrics: {
        attempts: planningRuns.length,
        firstPass,
        repaired,
        committed,
        rejected,
        firstPassRate: planningRuns.length > 0 ? firstPass / planningRuns.length : null,
        finalCommitRate: committed + rejected > 0 ? committed / (committed + rejected) : null,
      },
    };
  }

  getModelUsage() {
    const completed = this.#modelRequests.filter(request => request.status === "completed");
    const sum = (key: "input" | "output" | "cachedInput" | "uncachedInput" | "reasoning" | "total") =>
      completed.reduce((count, request) => count + (request.tokens[key] ?? 0), 0);
    const reported = completed.filter(request => request.tokens.input !== null && request.tokens.cachedInput !== null);
    const eligibleInput = reported.reduce((count, request) => count + (request.tokens.input ?? 0), 0);
    const eligibleCached = reported.reduce((count, request) => count + (request.tokens.cachedInput ?? 0), 0);
    return { requests: completed.length, totals: { input: sum("input"), output: sum("output"), cachedInput: sum("cachedInput"),
      uncachedInput: sum("uncachedInput"), reasoning: sum("reasoning"), total: sum("total") },
      cacheHitRate: eligibleInput > 0 ? eligibleCached / eligibleInput : null,
      cacheReportedRequests: reported.length,
      recent: this.#modelRequests.slice(-12) };
  }

  setFinalGoal(recordSig: string, objective: string) {
    const session = this.#requireSession(recordSig);
    if (session.status !== "running" || session.decisionPhase === "deciding")
      throw new Error("final goal can only be set while the session is observing");
    const runtime = session.taskGoalRuntime;
    if (!runtime?.config.enabled) throw new Error("TaskGoal runtime is unavailable for this workspace");
    return runtime.setOperatorGlobalGoal(objective, session.tickId);
  }

  async refreshTaskGoalState(recordSig: string) {
    const session = this.#requireSession(recordSig);
    if (session.cpReachable && session.taskGoalRuntime?.config.enabled) {
      await this.#refreshTaskGoalExecutorCatalog({
        runtime: session.taskGoalRuntime,
        session,
        tickId: session.tickId,
      });
    }
    return this.getTaskGoalState(recordSig);
  }

  async resolveTaskGoalApproval(input: {
    recordSig: string;
    taskGoalId: string;
    decision: "approve" | "reject";
    decidedBy: string;
    reason?: string;
  }) {
    const session = this.#requireSession(input.recordSig);
    const runtime = session.taskGoalRuntime;
    if (!runtime?.config.enabled) throw new Error("TaskGoal runtime is unavailable for this workspace");
    const approval = await runtime.resolveTaskGoalApproval({
      taskGoalId: input.taskGoalId,
      decision: input.decision,
      decidedBy: input.decidedBy,
      reason: input.reason,
      tickId: session.tickId,
    });
    this.#projectTaskGoalRuntimeState(session);
    return {
      recordSig: input.recordSig,
      approval,
      taskGoal: runtime.graph.get(input.taskGoalId),
    };
  }

  getExecutorState(recordSig: string): ExecutorState {
    const scenario = this.#requireScenario(recordSig);
    const session = this.#requireSession(recordSig);
    const registry = session.fastExecutorRegistry;
    const todos = session.blackboard.readTodoRegion();
    const agentExecutors = (session.taskGoalRuntime?.catalog.all() ?? [])
      .filter((entry) => entry.catalogSource === "agent_api");
    const agentExecutorById = new Map(
      agentExecutors.map((entry) => [entry.executorId, entry]),
    );
    const executors = this.#executorSummaries(
      registry,
      session.lastSnapshot,
      todos,
      scenario,
    ).map((executor) => ({
      ...executor,
      agentExecutor: agentExecutorById.get(executor.executorId),
    }));
    const goalMappings = this.#scenarioGoalRecords(scenario).map((goal) => {
      const candidates = registry?.resolveForGoal(goal.matchKey) ?? [];
      const selected = this.#selectPreferredExecutor(candidates);
      return {
        goalId: goal.goalId,
        goalType: goal.goalType,
        title: goal.title,
        matchKey: goal.matchKey,
        selectedExecutorId: selected?.executorId ?? null,
        candidateExecutorIds: candidates.map((executor) => executor.executorId),
        available: candidates.length > 0,
      };
    });
    const todoMappings = todos.map((todo) => {
      const executor = registry?.getByExecutorId(todo.executorId);
      return {
        todoId: todo.todoId,
        title: todo.title,
        state: todo.state,
        goalId: todo.goalId,
        executorId: todo.executorId,
        executorAvailable: Boolean(executor),
        supportsExecuteTodo: Boolean(executor?.executeTodo),
        handlesTodoTypes: executor?.handlesTodoTypes ?? executor?.handlesGoalTypes ?? [],
        runtimeBinding: executor?.runtimeBinding,
        dependsOn: todo.dependsOn,
        trigger: todo.trigger,
        lastCommandIds: todo.lastCommandIds ?? [],
        blockedReason: todo.blockedReason ?? null,
        pendingReason: todo.pendingReason ?? null,
        waitingDependencyIds: todo.waitingDependencyIds ?? [],
      };
    });
    return {
      recordSig,
      enabled: Boolean(registry),
      executorCount: executors.length,
      executors,
      runtimeExecutorCount: executors.filter((executor) => Boolean(executor.runtimeBinding)).length,
      runtimeExecutors: executors.filter((executor) => Boolean(executor.runtimeBinding)),
      systemExecutors: executors.filter((executor) => !executor.runtimeBinding),
      agentExecutorCount: agentExecutors.length,
      agentExecutors,
      agentCatalogHealth: session.taskGoalRuntime?.catalog.health() ?? {
        source: "uninitialized",
        degraded: false,
      },
      goalMappings,
      todoMappings,
    };
  }

  async refreshExecutorState(recordSig: string): Promise<ExecutorState> {
    const session = this.#requireSession(recordSig);
    if (session.cpReachable && session.taskGoalRuntime?.config.enabled) {
      await this.#refreshTaskGoalExecutorCatalog({
        runtime: session.taskGoalRuntime,
        session,
        tickId: session.tickId,
      });
    }
    return this.getExecutorState(recordSig);
  }

  getSlowDecisionState(recordSig: string) {
    const scenario = this.#requireScenario(recordSig);
    const session = this.#requireSession(recordSig);
    const executorState = this.getExecutorState(recordSig);
    const todoEnabled = Boolean(
      scenario.runtime.slowDecision?.enabled &&
        scenario.runtime.slowDecision.todoEnabled,
    );
    const todoOutput = this.#todoSummaryWithDisplay(recordSig, executorState);
    const todoDisplay: TodoDisplayProjection = {
      items: todoOutput.displayItems,
      counts: countTodoDisplayItems(todoOutput.displayItems),
    };
    const legacyStatus = session.slowDecision ?? { status: "idle" as const };
    const legacyOutput =
      session.blackboard.read("slowDecision", "latest")?.value ?? null;
    const decisionTrace = Array.from(session.blackboard.readRegion("decisionTrace").values())
      .map((entry) => entry.value)
      .filter((value): value is Record<string, unknown> =>
        Boolean(value && typeof value === "object" && !Array.isArray(value)),
      )
      .sort((left, right) => Number(right.tickId ?? 0) - Number(left.tickId ?? 0))
      .slice(0, 8);
    return {
      recordSig,
      mode: todoEnabled ? "todo" : "legacy",
      status: todoEnabled
        ? session.todoSchedulerActive
          ? "todo_running"
          : session.todoScheduler
            ? "todo_ready"
            : "todo_disabled"
        : legacyStatus.status,
      tickId: session.tickId,
      todoEnabled,
      decisionPhase: session.decisionPhase,
      todoSchedulerActive: Boolean(session.todoSchedulerActive),
      legacyStatus,
      legacyOutput,
      decisionTrace,
      todoOutput: todoEnabled ? todoOutput : null,
      todoDisplay,
      executors: executorState.executors,
      runtimeExecutors: executorState.runtimeExecutors,
      systemExecutors: executorState.systemExecutors,
      agentExecutors: executorState.agentExecutors,
      agentCatalogHealth: executorState.agentCatalogHealth,
      goalMappings: executorState.goalMappings,
      todoMappings: executorState.todoMappings,
    };
  }

  createTodo(recordSig: string, input: Partial<TodoItem>): TodoItem {
    const session = this.#requireSession(recordSig);
    const executorId = this.#requiredString(input.executorId, "executorId");
    this.#assertTodoExecutor(session, executorId, input.state ?? "pending");
    const tickId = session.tickId;
    const todo: TodoItem = {
      todoId:
        typeof input.todoId === "string" && input.todoId.length > 0
          ? input.todoId
          : `todo_manual_${tickId}_${Date.now()}`,
      title: this.#requiredString(input.title, "title"),
      description:
        typeof input.description === "string" && input.description.length > 0
          ? input.description
          : this.#requiredString(input.title, "title"),
      state: input.state ?? "pending",
      goalId:
        typeof input.goalId === "string" && input.goalId.length > 0
          ? input.goalId
          : "manual",
      executorId,
      executorParams: this.#objectRecord(input.executorParams),
      priority: Number.isFinite(Number(input.priority)) ? Number(input.priority) : 0,
      dependsOn: Array.isArray(input.dependsOn)
        ? input.dependsOn.filter((value): value is string => typeof value === "string")
        : [],
      trigger: this.#normalizeTodoTrigger(input.trigger),
      createdAtTick: input.createdAtTick ?? tickId,
      updatedAtTick: tickId,
      completedAtTick:
        input.state === "completed" ? input.completedAtTick ?? tickId : input.completedAtTick,
      blockedReason: input.blockedReason,
      lastCommandIds: input.lastCommandIds,
    };
    this.#writeTodo(session, todo);
    return todo;
  }

  updateTodo(recordSig: string, todoId: string, patch: Partial<TodoItem>): TodoItem {
    const session = this.#requireSession(recordSig);
    const current = session.blackboard.read<TodoItem>("todo", todoId)?.value;
    if (!current) {
      throw new Error(`todo not found: ${todoId}`);
    }
    const nextExecutorId = patch.executorId ?? current.executorId;
    const nextState = patch.state ?? current.state;
    this.#assertTodoExecutor(session, nextExecutorId, nextState);
    const next: TodoItem = {
      ...current,
      ...patch,
      todoId: current.todoId,
      executorId: nextExecutorId,
      state: nextState,
      executorParams: patch.executorParams
        ? this.#objectRecord(patch.executorParams)
        : current.executorParams,
      dependsOn: patch.dependsOn
        ? patch.dependsOn.filter((value): value is string => typeof value === "string")
        : current.dependsOn,
      trigger: patch.trigger ? this.#normalizeTodoTrigger(patch.trigger) : current.trigger,
      updatedAtTick: session.tickId,
      completedAtTick:
        nextState === "completed"
          ? patch.completedAtTick ?? current.completedAtTick ?? session.tickId
          : patch.completedAtTick,
    };
    this.#writeTodo(session, next);
    return next;
  }

  listSessions() {
    return {
      sessions: Array.from(this.#sessions.values())
        .map((session) => ({
          recordSig: session.recordSig,
          workflow: session.workflow,
          status: session.status,
          tickId: session.tickId,
          tickHz: session.tickHz,
          decisionMode: session.decisionMode,
          decisionPhase: session.decisionPhase,
          health: session.health,
          cpReachable: session.cpReachable,
          controlPlaneRecovery: {
            status: session.cpReachable ? "connected" : "waiting_reconnect",
            consecutiveFailures: session.cpFailureCount,
            disconnectedAt: session.cpDisconnectedAt ?? null,
            nextRetryAt: session.cpNextRetryAt ?? null,
            retryDelayMs: session.cpRetryDelayMs,
            retainedTickId: session.tickId,
          },
          lastDispatch: session.lastDispatch,
          activeAgents: session.activeAgents,
          simTime: session.lastSnapshot?.simTime ?? 0,
          slowDecision: session.slowDecision ?? { status: "idle" },
          worldTick: {
            running: Boolean(session.tickPromise),
            lastTickId: session.tickId,
          },
          decisionCycle: {
            running: Boolean(session.decisionPromise),
            pendingTickId: session.pendingDecisionTickId ?? null,
            lastStartedTickId: session.lastDecisionStartedTickId ?? 0,
            lastCompletedTickId: session.lastDecisionCompletedTickId ?? 0,
          },
          taskGoalRuntime: this.#taskGoalRuntimeProjection(session),
          oodaEventState: session.oodaEventState,
        }))
        .sort((left, right) => {
          if (left.status !== right.status) {
            return left.status === "running" ? -1 : 1;
          }
          return right.tickId - left.tickId;
        }),
    };
  }

  getSessionEvents(recordSig: string, limit = 20) {
    const session = this.#requireSession(recordSig);
    return {
      recordSig,
      events: session.recentEvents.slice(0, Math.max(1, limit)),
    };
  }

  getRecentTickSummaries(recordSig: string, limit = 20) {
    const session = this.#requireSession(recordSig);
    const summaries = Array.from(session.tickHistory.values())
      .sort((left, right) => right.tickId - left.tickId)
      .slice(0, Math.max(1, limit))
      .map((tick) => ({
        tickId: tick.tickId,
        simTime: tick.snapshot.simTime,
        snapshotRef: tick.snapshot.snapshotRef ?? null,
        proposalCount: tick.proposals.length,
        approvedActionCount: tick.reviewDecision.approvedActions.length,
        approvedCommandCount: tick.reviewDecision.approvedCommands.length,
        rejectedActionCount: tick.reviewDecision.rejectedActions.length,
        dispatchCount:
          (tick.dispatchResult.results as Array<unknown> | undefined)?.length ?? 0,
        traceStatus: tick.oodaTrace?.status ?? null,
        diagnosticCount: tick.oodaTrace?.diagnostics.length ?? 0,
        warningCount: tick.oodaTrace?.diagnostics.filter((diagnostic) =>
          diagnostic.severity === "warn" || diagnostic.severity === "error",
        ).length ?? 0,
      }));

    return {
      recordSig,
      ticks: summaries,
    };
  }

  getTickDetail(recordSig: string, tickId: number) {
    const session = this.#requireSession(recordSig);
    const tick = session.tickHistory.get(tickId);
    if (!tick) {
      throw new Error(`tick not found: ${tickId}`);
    }

    // Enrich proposals with kind/role from AgentSpec
    const scenario = this.#requireScenario(recordSig);
    const agentMeta = new Map(
      scenario.agents.map((a) => [a.agentId, { kind: a.kind, role: a.role }]),
    );
    const enrichedProposals = tick.proposals.map((p) => {
      const meta = agentMeta.get(p.agentId);
      return { ...p, kind: meta?.kind ?? "custom", role: meta?.role ?? "\u2014" };
    });

    return {
      ...tick,
      snapshot: enrichSnapshotWorldEvents(tick.snapshot, { scenario }),
      proposals: enrichedProposals,
    };
  }

  async close() {
    await Promise.all(
      Array.from(this.#sessions.keys(), async (recordSig) => {
        await this.stopSession({ recordSig }).catch(() => undefined);
      }),
    );
    if (this.#controlPlane instanceof LegacyV1ControlPlane) {
      this.#controlPlane.close();
    }
  }

  getLLMConfig() {
    const llm = this.#config.llm;
    const models = this.#config.models.defaults;
    const configuredApiKey = llm.apiKey ?? process.env[llm.apiKeyEnv];
    return {
      provider: llm.provider,
      baseUrl: llm.baseUrl,
      configPath: this.#configPath,
      apiKeyConfigured: Boolean(configuredApiKey),
      apiKeyMasked: this.#maskApiKey(llm.apiKey),
      apiKeyEnv: llm.apiKeyEnv,
      temperature: llm.temperature,
      planner: models.planner,
      reviewer: models.reviewer,
    };
  }

  getLLMStatus() {
    return {
      provider: this.#config.llm.provider,
      planner: this.#config.models.defaults.planner,
      reviewer: this.#config.models.defaults.reviewer,
    };
  }

  async pingLLM() {
    return this.#llmProvider.ping();
  }

  async fetchWorldSnapshot(recordSig?: string) {
    const sig = recordSig ?? this.#scenarios.keys().next().value ?? "_observe_";
    const retainedSession = this.#sessions.get(String(sig));
    if (
      retainedSession &&
      !retainedSession.cpReachable &&
      retainedSession.lastSnapshot
    ) {
      const retained = enrichSnapshotWorldEvents(retainedSession.lastSnapshot, {
        scenario: this.#scenarios.get(String(sig)),
      });
      return {
        simTime: retained.simTime,
        platforms: retained.platforms,
        targets: retained.targets,
        tracks: retained.tracks,
        currentTargets: projectCurrentTargets(retained),
        formations: retained.formations,
        resourceState: retained.resourceState,
        recentEvents: (retained.recentEvents ?? []).slice(0, 20),
        worldEventState: retained.worldEventState,
        health: retained.health,
        executorState: this.getExecutorState(String(sig)),
        stale: true,
        retainedTickId: retainedSession.tickId,
      };
    }
    await this.#maybeAutoReconnectV1("fetch_world_snapshot");
    const rawSnapshot = await this.#controlPlane.getSnapshot({
      recordSig: String(sig),
      view: "compact",
    });
    const session = this.#sessions.get(String(sig));
    if (session) this.#markControlPlaneRecovered(session);
    if (session) {
      this.#applyPreTaskTrackFusion(session, rawSnapshot, session.tickId);
    }
    const scenario = this.#scenarios.get(String(sig));
    const snapshot = enrichSnapshotWorldEvents(rawSnapshot, { scenario });
    if (session && snapshot.platforms.length > 0) {
      session.lastSnapshot = snapshot;
      session.health = snapshot.health.gaeactor;
      session.cpReachable = true;
      this.#refreshRuntimeActionExecutors(session, snapshot);
    }
    const executorState = session
      ? this.getExecutorState(String(sig))
      : this.#runtimeExecutorStateFromSnapshot(String(sig), snapshot);
    return {
      simTime: snapshot.simTime,
      platforms: snapshot.platforms,
      targets: snapshot.targets,
      tracks: snapshot.tracks,
      currentTargets: projectCurrentTargets(snapshot),
      formations: snapshot.formations,
      resourceState: snapshot.resourceState,
      recentEvents: (snapshot.recentEvents ?? []).slice(0, 20),
      worldEventState: snapshot.worldEventState,
      health: snapshot.health,
      executorState,
      stale: false,
      retainedTickId: session?.tickId ?? null,
    };
  }

  #emptyRuntimeSnapshot(recordSig: string): RuntimeSnapshot {
    return {
      recordSig,
      schemaVersion: "v1",
      tickTime: 0,
      simTime: 0,
      stepFreq: 0,
      platforms: [],
      tracks: [],
      targets: [],
      formations: [],
      resourceState: [],
      recentEvents: [],
      commandAcks: [],
      health: { gaeactor: "unknown" },
    };
  }

  async listAvailableWorkspaces() {
    const root = this.#config.workspaces.root;
    let entries: Dirent[];
    try {
      entries = await readdir(root, { withFileTypes: true });
    } catch (error) {
      if ((error as NodeJS.ErrnoException).code === "ENOENT") return [];
      throw error;
    }

    const results: Array<{
      workspacePath: string;
      recordSig: string;
      name: string;
      loaded: boolean;
    }> = [];

    for (const entry of entries) {
      if (!entry.isDirectory() || entry.name.startsWith(".")) continue;
      const wsPath = path.join(root, entry.name);
      try {
        const raw = await readFileFS(path.join(wsPath, "runtime.json"), "utf8");
        const parsed = JSON.parse(raw) as { recordSig?: string };
        const recordSig = parsed.recordSig ?? entry.name;
        results.push({
          workspacePath: wsPath,
          recordSig,
          name: entry.name,
          loaded: this.#scenarios.has(recordSig),
        });
      } catch {
        // Reusable Agent workspaces have role contracts but no legacy runtime.json.
        const agentEntries = await readdir(path.join(wsPath, ".agents"), { withFileTypes: true }).catch(() => []);
        if (!agentEntries.some(agent => agent.isFile() && agent.name.endsWith(".md"))) continue;
        results.push({
          workspacePath: wsPath,
          recordSig: entry.name,
          name: entry.name,
          loaded: [...this.#scenarios.values()].some(scenario => scenario.workspacePath === wsPath),
        });
      }
    }

    return results.sort((a, b) => a.name.localeCompare(b.name));
  }

  listScenarios() {
    return Array.from(this.#scenarios.entries()).map(([recordSig, scenario]) => ({
      recordSig,
      workspacePath: scenario.workspacePath ?? null,
      agentCount: scenario.agents.length,
      workflowNames: scenario.workflows.map((w) => w.name),
      workspaceVersion: scenario.workspaceVersion,
    }));
  }

  async reconfigureLLM(subConfig: {
    provider?: "mock" | "openai-compatible";
    baseUrl?: string;
    apiKey?: string;
    temperature?: number;
    planner?: string;
    reviewer?: string;
  }) {
    const newLlm = { ...this.#config.llm };
    const shouldPersistApiKey =
      subConfig.apiKey !== undefined &&
      subConfig.apiKey !== this.#maskApiKey(this.#config.llm.apiKey);
    if (subConfig.provider) newLlm.provider = subConfig.provider;
    if (subConfig.baseUrl) newLlm.baseUrl = subConfig.baseUrl;
    if (shouldPersistApiKey) {
      newLlm.apiKey = subConfig.apiKey;
    }
    if (subConfig.temperature !== undefined) newLlm.temperature = subConfig.temperature;

    const newModels = {
      ...this.#config.models,
      defaults: { ...this.#config.models.defaults },
    };
    if (subConfig.planner) newModels.defaults.planner = subConfig.planner;
    if (subConfig.reviewer) newModels.defaults.reviewer = subConfig.reviewer;

    const newProvider = createLlmProvider({
      ...this.#config,
      llm: newLlm,
      models: newModels,
    });
    await this.#persistLLMConfig({
      llm: newLlm,
      models: newModels,
      persistApiKey: shouldPersistApiKey,
    });
    this.#agentExecutor = new AgentExecutor({ provider: newProvider });
    this.#llmProvider = newProvider;
    this.#config = { ...this.#config, llm: newLlm, models: newModels };

    this.#logger.info(
      { provider: newLlm.provider, planner: newModels.defaults.planner, reviewer: newModels.defaults.reviewer },
      "LLM config reconfigured",
    );

    return this.getLLMConfig();
  }

  async #persistLLMConfig(input: {
    llm: RuntimeAgentConfig["llm"];
    models: RuntimeAgentConfig["models"];
    persistApiKey: boolean;
  }) {
    if (!this.#configPath) return;

    let parsed: Record<string, unknown>;
    try {
      const rawConfig = await readFileFS(this.#configPath, "utf8").catch(
        (error: NodeJS.ErrnoException) => {
          if (error.code === "ENOENT") return "{}";
          throw error;
        },
      );
      parsed = rawConfig.trim()
        ? (JSON5.parse(rawConfig) as Record<string, unknown>)
        : {};
    } catch (error) {
      throw new Error(
        `failed to read runtime-agent config file ${this.#configPath}: ${(error as Error).message}`,
      );
    }

    const existingLlm = this.#objectRecord(parsed.llm);
    const persistedLlm: Record<string, unknown> = {
      ...existingLlm,
      provider: input.llm.provider,
      baseUrl: input.llm.baseUrl,
      apiKeyEnv: input.llm.apiKeyEnv,
      temperature: input.llm.temperature,
    };
    if (input.persistApiKey && input.llm.apiKey) {
      persistedLlm.apiKey = input.llm.apiKey;
    }

    const existingModels = this.#objectRecord(parsed.models);
    const existingDefaults = this.#objectRecord(existingModels.defaults);
    const persistedModels = {
      ...existingModels,
      defaults: {
        ...existingDefaults,
        planner: input.models.defaults.planner,
        reviewer: input.models.defaults.reviewer,
        extractor: input.models.defaults.extractor,
      },
    };

    const persistedConfig = {
      ...parsed,
      llm: persistedLlm,
      models: persistedModels,
    };
    await writeFile(this.#configPath, `${JSON.stringify(persistedConfig, null, 2)}\n`, "utf8");
  }

  #writeTodo(session: SessionState, todo: TodoItem): void {
    const factType =
      todo.state === "completed"
        ? "todo.completed"
        : todo.state === "blocked"
          ? "todo.blocked"
          : "todo.entry";
    session.blackboard.writeFact("todo", todo.todoId, todo, { agentId: "runtime-manager" }, {
      factType,
      source: "runtime",
    });
  }

  #assertTodoExecutor(
    session: SessionState,
    executorId: string,
    state: TodoState,
  ): void {
    if (state === "blocked") return;
    if (!session.fastExecutorRegistry) {
      throw new Error("TODO requires an executor registry");
    }
    if (!session.fastExecutorRegistry.getByExecutorId(executorId)) {
      throw new Error(`todo executor not found: ${executorId}`);
    }
  }

  #normalizeTodoTrigger(trigger: unknown): TodoTrigger {
    const raw = this.#objectRecord(trigger);
    const type = String(raw.type ?? "immediate");
    if (type === "on_event") {
      const eventTypes = Array.isArray(raw.eventTypes)
        ? raw.eventTypes.filter((value): value is string => typeof value === "string")
        : [];
      return { type: "on_event", eventTypes };
    }
    if (type === "on_tick") {
      const everyTicks = Math.max(1, Math.round(Number(raw.everyTicks ?? 1)));
      return { type: "on_tick", everyTicks };
    }
    if (type === "on_blackboard_change") {
      return {
        type: "on_blackboard_change",
        blackboardRegion:
          typeof raw.blackboardRegion === "string" && raw.blackboardRegion.length > 0
            ? raw.blackboardRegion
            : "todo",
        blackboardKey:
          typeof raw.blackboardKey === "string" ? raw.blackboardKey : undefined,
        minRevision: Number.isFinite(Number(raw.minRevision))
          ? Number(raw.minRevision)
          : undefined,
      };
    }
    return { type: "immediate" };
  }

  #requiredString(value: unknown, field: string): string {
    if (typeof value === "string" && value.trim().length > 0) {
      return value.trim();
    }
    throw new Error(`missing required todo field: ${field}`);
  }

  #maskApiKey(apiKey?: string) {
    if (!apiKey) return undefined;
    return `${apiKey.slice(0, 7)}***`;
  }

  #objectRecord(value: unknown): Record<string, unknown> {
    if (!value || typeof value !== "object" || Array.isArray(value)) return {};
    return { ...(value as Record<string, unknown>) };
  }

  #dropUndefined(value: Record<string, unknown>): Record<string, unknown> {
    return Object.fromEntries(
      Object.entries(value).filter(([, entry]) => entry !== undefined),
    );
  }

  #positiveInteger(value: unknown, fallback: number): number {
    const parsed = Number(value);
    return Number.isFinite(parsed) && parsed > 0
      ? Math.max(1, Math.round(parsed))
      : fallback;
  }

  #positiveNumber(value: unknown, fallback: number): number {
    const parsed = Number(value);
    return Number.isFinite(parsed) && parsed > 0 ? parsed : fallback;
  }

  #nonNegativeInteger(value: unknown, fallback: number): number {
    const parsed = Number(value);
    return Number.isFinite(parsed) && parsed >= 0
      ? Math.max(0, Math.round(parsed))
      : fallback;
  }

  #optionalBooleanValue(value: unknown, fallback?: boolean): boolean | undefined {
    if (value === undefined || value === null || value === "") return fallback;
    return this.#booleanValue(value, fallback ?? false);
  }

  #booleanValue(value: unknown, fallback: boolean): boolean {
    if (typeof value === "boolean") return value;
    if (typeof value === "string") {
      const normalized = value.trim().toLowerCase();
      if (["1", "true", "yes", "on"].includes(normalized)) return true;
      if (["0", "false", "no", "off"].includes(normalized)) return false;
    }
    return fallback;
  }

  #refreshRuntimeActionExecutors(session: SessionState, snapshot: RuntimeSnapshot): void {
    if (!session.fastExecutorRegistry) return;
    if (snapshot.platforms.length === 0) {
      this.#logger.warn(
        { recordSig: session.recordSig, tickId: session.tickId },
        "skip runtime action executor refresh from empty snapshot",
      );
      return;
    }
    const executors = createRuntimeActionExecutors(snapshot);
    if (executors.length === 0 && session.runtimeActionExecutorSignature) {
      this.#logger.warn(
        { recordSig: session.recordSig, tickId: session.tickId },
        "skip clearing runtime action executors from action-empty snapshot",
      );
      return;
    }
    const signature = executors
      .map((executor) => executor.executorId)
      .sort()
      .join("|");
    session.fastExecutorRegistry.replaceRuntimeBoundExecutors(executors);
    if (session.runtimeActionExecutorSignature === signature) return;
    session.runtimeActionExecutorSignature = signature;
    const bindings = executors.map((executor) => executor.runtimeBinding);
    session.blackboard.write(
      "executors",
      "runtime-actions",
      {
        count: executors.length,
        bindings,
      },
      { agentId: "runtime-manager" },
    );
    this.#logger.info(
      {
        recordSig: session.recordSig,
        tickId: session.tickId,
        runtimeExecutorCount: executors.length,
        bindings: bindings.slice(0, 20),
      },
      "runtime action executors refreshed from snapshot entity actions",
    );
  }

  #executorSummaries(
    registry?: FastExecutorRegistry,
    snapshot?: RuntimeSnapshot,
    todos: TodoItem[] = [],
    scenario?: LoadedScenario,
  ): ExecutorSummary[] {
    if (!registry) return [];
    return this.#executorSummariesFromList(registry.all(), snapshot, todos, scenario);
  }

  #executorSummariesFromList(
    executors: FastExecutor[],
    snapshot?: RuntimeSnapshot,
    todos: TodoItem[] = [],
    scenario?: LoadedScenario,
  ): ExecutorSummary[] {
    const profile = scenario ? domainProfile(scenario) : undefined;
    return executors.map((executor) => {
      const platform = this.#platformForExecutor(snapshot, executor);
      const todo = this.#activeTodoForExecutor(todos, executor);
      return {
        executorId: executor.executorId,
        handlesGoalTypes: executor.handlesGoalTypes,
        handlesTodoTypes: executor.handlesTodoTypes ?? executor.handlesGoalTypes,
        supportsExecuteTodo: typeof executor.executeTodo === "function",
        runtimeBinding: executor.runtimeBinding,
        display: normalizeExecutorDisplay({
          executor,
          platform,
          domainProfile: profile,
          statusLabel: "可用",
          currentTaskLabel: todo ? (todo.title || todo.goalId || todo.todoId) : "空闲",
          targetLabel: this.#targetLabelFromTodo(todo, snapshot),
          raw: { executor, platform, currentTask: todo ?? null },
        }),
      };
    });
  }

  #runtimeExecutorStateFromSnapshot(
    recordSig: string,
    snapshot: RuntimeSnapshot,
  ): ExecutorState {
    const runtimeExecutors = this.#executorSummariesFromList(
      createRuntimeActionExecutors(snapshot),
      snapshot,
      [],
      this.#scenarios.get(recordSig),
    );
    return {
      recordSig,
      enabled: runtimeExecutors.length > 0,
      executorCount: runtimeExecutors.length,
      executors: runtimeExecutors,
      runtimeExecutorCount: runtimeExecutors.length,
      runtimeExecutors,
      systemExecutors: [],
      agentExecutorCount: 0,
      agentExecutors: [],
      agentCatalogHealth: {
        source: "uninitialized",
        degraded: false,
      },
      goalMappings: [],
      todoMappings: [],
    };
  }

  #platformForExecutor(
    snapshot: RuntimeSnapshot | undefined,
    executor: FastExecutor,
  ): Record<string, unknown> | undefined {
    const instanceId = executor.runtimeBinding?.instanceId;
    if (!snapshot || !instanceId) return undefined;
    return snapshot.platforms.find((platform) =>
      String(platform.agentId ?? platform.id ?? "") === instanceId,
    );
  }

  #activeTodoForExecutor(
    todos: TodoItem[],
    executor: FastExecutor,
  ): TodoItem | undefined {
    const activeStates = activeTodoStates();
    const activeTodos = todos.filter((todo) => activeStates.has(todo.state));
    return activeTodos.find((todo) => todo.executorId === executor.executorId) ??
      activeTodos.find((todo) =>
        executor.runtimeBinding?.instanceId &&
        todo.executorParams &&
        String(todo.executorParams.agentId ?? todo.executorParams.agent_id ?? "") ===
          executor.runtimeBinding.instanceId,
      );
  }

  #targetLabelFromTodo(
    todo: TodoItem | undefined,
    snapshot: RuntimeSnapshot | undefined,
  ): string | undefined {
    if (!todo) return undefined;
    const params = todo.executorParams ?? {};
    const targetId = String(
      params.targetId ??
        params.target_id ??
        params.fireSourceId ??
        params.TargetFireSourceId ??
        "",
    );
    if (!targetId) return undefined;
    return this.#snapshotEntityLabel(targetId, snapshot) ?? targetId;
  }

  #snapshotEntityLabel(
    id: string,
    snapshot: RuntimeSnapshot | undefined,
  ): string | undefined {
    if (!snapshot) return undefined;
    const records = [
      ...snapshot.targets,
      ...snapshot.tracks,
      ...snapshot.platforms,
      ...snapshot.resourceState,
    ];
    const found = records.find((record) =>
      String(record.targetId ?? record.id ?? record.agentId ?? record.trackId ?? "") === id,
    );
    if (!found) return undefined;
    return String(
      found.targetName ??
        found.label ??
        found.agentName ??
        found.displayName ??
        found.name ??
        id,
    );
  }

  #scenarioGoalRecords(scenario: LoadedScenario) {
    const plan = scenario.plans?.[0];
    const goals = Array.isArray(plan?.data?.goals)
      ? (plan.data.goals as unknown[])
      : [];
    return goals.map((rawGoal, index) => {
      const goal = this.#objectRecord(rawGoal);
      const goalId = String(goal.id ?? goal.type ?? `goal_${index + 1}`);
      const goalType = String(goal.type ?? goal.id ?? goalId);
      return {
        goalId,
        goalType,
        title: String(goal.title ?? goal.description ?? goalId),
        matchKey: goalId,
      };
    });
  }

  #selectPreferredExecutor(
    executors: ReturnType<FastExecutorRegistry["resolveForGoal"]>,
  ) {
    return (
      executors.find((executor) => !executor.executorId.includes("legacy")) ??
      executors[0]
    );
  }

  #goalStateFromTodoState(state: TodoState): string {
    if (state === "completed") return "satisfied";
    if (state === "blocked") return "blocked";
    if (state === "cancelled") return "cancelled";
    if (state === "assigned" || state === "in_progress") return "active";
    return "pending";
  }

  async getControlPlaneStatus() {
    await this.#maybeAutoReconnectV1("control_plane_status");
    // Check for v1 legacy adapter
    if (this.#controlPlane instanceof LegacyV1ControlPlane) {
      const v1 = this.#controlPlane;
      const start = Date.now();
      const health = await v1.healthCheck();
      const latencyMs = Date.now() - start;
      return {
        mode: "LaViC-v1" as const,
        baseUrl: v1.hubUrl,
        hubManagerUrl: v1.hubManagerUrl,
        wsUrl: v1.wsUrl,
        iffcode: v1.iffcode,
        connected: health.ok,
        latencyMs,
        error: health.ok ? null : (health.error ?? null),
        simulation: health.ok ? await this.#deriveSimulationFromSessionsOrLiveSnapshot() : null,
      };
    }

    // Check if it's a ControlPlaneClient (real) or a demo fixture
    const isClient = this.#controlPlane instanceof ControlPlaneClient;
    if (!isClient) {
      return {
        mode: "fixture" as const,
        baseUrl: null,
        connected: true,
        latencyMs: 0,
        error: null,
        simulation: await this.#deriveSimulationFromSessionsOrLiveSnapshot(),
      };
    }

    const client = this.#controlPlane as ControlPlaneClient;
    const start = Date.now();
    const health = await client.healthCheck();
    const latencyMs = Date.now() - start;

    return {
      mode: "LaViC" as const,
      baseUrl: client.baseUrl,
      connected: health.ok,
      latencyMs,
      error: health.ok ? null : (health.error ?? null),
      simulation: health.ok ? await this.#deriveSimulationFromSessionsOrLiveSnapshot() : null,
    };
  }

  #deriveSimulationFromSessions() {
    for (const [, s] of this.#sessions) {
      const platforms = s.lastSnapshot?.platforms;
      if (platforms && platforms.length > 0) {
        return {
          running: true,
          platformCount: platforms.length,
          targetCount: s.lastSnapshot?.targets?.length ?? 0,
          lastTickId: s.tickId,
        };
      }
    }
    return { running: false, platformCount: 0, targetCount: 0 };
  }

  async #deriveSimulationFromSessionsOrLiveSnapshot() {
    const fromSessions = this.#deriveSimulationFromSessions();
    if (fromSessions.running) return fromSessions;
    const recordSig = this.#scenarios.keys().next().value;
    if (!recordSig) return fromSessions;
    try {
      const snapshot = await this.#controlPlane.getSnapshot({
        recordSig: String(recordSig),
        view: "compact",
      });
      const platforms = snapshot.platforms ?? [];
      if (platforms.length === 0) return fromSessions;
      return {
        running: true,
        platformCount: platforms.length,
        targetCount: snapshot.targets?.length ?? 0,
        simTime: snapshot.simTime,
        source: "live-snapshot",
      };
    } catch {
      return fromSessions;
    }
  }

  async runControlPlaneDiagnostic(): Promise<Record<string, unknown>> {
    // Check for v1 legacy adapter first
    if (this.#controlPlane instanceof LegacyV1ControlPlane) {
      const v1 = this.#controlPlane;
      const chain: Array<Record<string, unknown>> = [
        { hop: "runtime-agent", ok: true, label: "\u51B3\u7B56\u5F15\u64CE", detail: "\u672C\u5730\u8FD0\u884C\u4E2D" },
      ];

      // Ping hub
      let hubOk = false;
      let hubLatency = 0;
      let hubError: string | null = null;
      try {
        const t0 = Date.now();
        await fetch(`${v1.hubUrl}/getRunningSpeed`, { signal: AbortSignal.timeout(3000) });
        hubLatency = Date.now() - t0;
        hubOk = true;
      } catch (e) {
        hubError = (e as Error).message;
      }

      // Ping hub-manager
      let mgrOk = false;
      let mgrLatency = 0;
      let mgrError: string | null = null;
      try {
        const t0 = Date.now();
        await fetch(`${v1.hubManagerUrl}/getGroupStatus`, { signal: AbortSignal.timeout(3000) });
        mgrLatency = Date.now() - t0;
        mgrOk = true;
      } catch (e) {
        mgrError = (e as Error).message;
      }

      chain.push({
        hop: "gaeactor-Hub",
        ok: hubOk,
        label: "\u6570\u636E\u4E2D\u67A2",
        detail: hubOk ? `${v1.hubUrl} (${hubLatency}ms)` : (hubError ?? "\u4E0D\u53EF\u8FBE"),
      });
      chain.push({
        hop: "gaeactor-HubMgr",
        ok: mgrOk,
        label: "\u611F\u77E5/\u63A7\u5236",
        detail: mgrOk ? `${v1.hubManagerUrl} (${mgrLatency}ms)` : (mgrError ?? "\u4E0D\u53EF\u8FBE"),
      });

      // Try snapshot (engine check)
      let engOk = false;
      let engLatency = 0;
      let platformCount = 0;
      let targetCount = 0;
      let engDetail = "\u5FEB\u7167\u83B7\u53D6\u5931\u8D25";
      let gaeactorHealth = "unknown";
      let simTime = 0;

      if (hubOk && mgrOk) {
        try {
          const t0 = Date.now();
          const snapshot = await v1.getSnapshot({ recordSig: "_diag_v1_" });
          engLatency = Date.now() - t0;
          platformCount = snapshot.platforms?.length ?? 0;
          targetCount = snapshot.targets?.length ?? 0;
          gaeactorHealth = snapshot.health?.gaeactor ?? "unknown";
          simTime = snapshot.simTime ?? 0;
          if (platformCount > 0) {
            engOk = true;
            engDetail = `\u8FD0\u884C\u4E2D \u2014 ${platformCount} \u5E73\u53F0, ${targetCount} \u76EE\u6807, simTime=${simTime}s`;
          } else {
            engOk = false;
            engDetail = "\u5DF2\u8FDE\u63A5\u4F46\u4EFF\u771F\u672A\u542F\u52A8 \u2014 \u5FEB\u7167\u8FD4\u56DE 0 \u4E2A\u5E73\u53F0";
          }
        } catch (e) {
          engDetail = `\u5FEB\u7167\u5F02\u5E38: ${(e as Error).message}`;
        }
      } else {
        engDetail = "\u524D\u7F6E\u8282\u70B9\u4E0D\u901A\uFF0C\u8DF3\u8FC7\u68C0\u6D4B";
      }

      chain.push({
        hop: "gaeactor\u5F15\u64CE",
        ok: engOk,
        label: "\u4EFF\u771F\u5F15\u64CE",
        detail: engDetail,
      });

      const allOk = chain.every((h) => h.ok);
      return {
        mode: "LaViC-v1",
        connected: hubOk && mgrOk,
        hubUrl: v1.hubUrl,
        hubManagerUrl: v1.hubManagerUrl,
        chain,
        allOk,
        simulation: { launched: engOk, platformCount, targetCount, gaeactorHealth, simTime },
        diagnostic: allOk ? "\u5168\u94FE\u8DEF\u8FDE\u901A\uFF0C\u4EFF\u771F\u8FD0\u884C\u4E2D" : "\u94FE\u8DEF\u5B58\u5728\u65AD\u70B9\uFF0C\u8BF7\u68C0\u67E5\u4E0A\u65B9\u7684\u9010\u8DF3\u72B6\u6001",
        recommendation: allOk ? "\u4E00\u5207\u5C31\u7EEA\uFF0C\u53EF\u4EE5\u70B9\u51FB\u300C\u5F00\u59CB\u51B3\u7B56\u300D\u3002" : "\u6839\u636E\u4E0A\u65B9 \u2717 \u6807\u8BB0\u68C0\u67E5\u5BF9\u5E94\u670D\u52A1\u3002",
        checks: {
          healthCheck: { ok: hubOk && mgrOk, hub: { ok: hubOk, latencyMs: hubLatency }, hubManager: { ok: mgrOk, latencyMs: mgrLatency } },
          snapshot: engOk,
          simulationLaunched: engOk,
          backend: gaeactorHealth,
        },
      };
    }

    const isClient = this.#controlPlane instanceof ControlPlaneClient;
    if (!isClient) {
      return {
        mode: "fixture",
        connected: true,
        chain: [
          { hop: "runtime-agent", ok: true, label: "\u51B3\u7B56\u5F15\u64CE", detail: "\u672C\u5730\u8FD0\u884C\u4E2D" },
          { hop: "fixture", ok: true, label: "\u5185\u7F6E\u573A\u666F", detail: "\u4E0D\u4F9D\u8D56\u5916\u90E8 LaViC" },
        ],
        allOk: true,
        diagnostic: "\u5185\u7F6E Fixture \u6A21\u5F0F\uFF0C\u4E0D\u4F9D\u8D56\u5916\u90E8 LaViC",
        recommendation: "\u53EF\u6B63\u5E38\u4F7F\u7528\u6F14\u793A\u529F\u80FD\u3002\u5207\u6362\u5230\u751F\u4EA7\u6A21\u5F0F\u8BF7\u914D\u7F6E LaViC \u8FDE\u63A5\u3002",
      };
    }

    const client = this.#controlPlane as ControlPlaneClient;
    const baseUrl = client.baseUrl;

    const chain: Array<Record<string, unknown>> = [
      { hop: "runtime-agent", ok: true, label: "\u51B3\u7B56\u5F15\u64CE", detail: "\u672C\u5730\u8FD0\u884C\u4E2D" },
    ];

    // Step 1: gaeactor-cli health check
    const hcStart = Date.now();
    const health = await client.healthCheck();
    const hcLatency = Date.now() - hcStart;

    chain.push({
      hop: "gaeactor-cli",
      ok: health.ok,
      label: "CLI\u4EE3\u7406",
      detail: health.ok ? `${baseUrl} (${hcLatency}ms)` : (health.error ?? "\u4E0D\u53EF\u8FBE"),
    });

    if (!health.ok) {
      return {
        mode: "LaViC",
        connected: false,
        baseUrl,
        chain,
        allOk: false,
        diagnostic: `\u65E0\u6CD5\u8FDE\u63A5 gaeactor-cli (${baseUrl})`,
        recommendation: "\u8BF7\u786E\u8BA4 gaeactor-cli \u5DF2\u542F\u52A8\u4E14\u7AEF\u53E3\u6B63\u786E\u3002",
        checks: { healthCheck: { ok: false, latencyMs: hcLatency, error: health.error } },
      };
    }

    // Step 2: Get capabilities
    let capabilities: Record<string, unknown> | null = null;
    try {
      capabilities = await client.getCapabilities();
    } catch { /* non-critical */ }

    // Step 3: Try snapshot (engine check)
    let snapshotOk = false;
    let snapshotLatency = 0;
    let platformCount = 0;
    let targetCount = 0;
    let trackCount = 0;
    let gaeactorHealth = "unknown";
    let snapshotError: string | null = null;
    let simTime = 0;

    try {
      const snapStart = Date.now();
      const snapshot = await client.getSnapshot({ recordSig: "_diag_", view: "compact" });
      snapshotLatency = Date.now() - snapStart;
      snapshotOk = true;
      platformCount = snapshot.platforms?.length ?? 0;
      targetCount = snapshot.targets?.length ?? 0;
      trackCount = snapshot.tracks?.length ?? 0;
      gaeactorHealth = snapshot.health?.gaeactor ?? "unknown";
      simTime = snapshot.simTime ?? 0;
    } catch (e) {
      snapshotError = (e as Error).message;
    }

    let engOk = false;
    let engDetail: string;
    if (!snapshotOk) {
      engDetail = snapshotError ? `\u5FEB\u7167\u5F02\u5E38: ${snapshotError}` : "\u5FEB\u7167\u83B7\u53D6\u5931\u8D25";
    } else if (platformCount === 0) {
      engDetail = "\u5DF2\u8FDE\u63A5\u4F46\u4EFF\u771F\u672A\u542F\u52A8 \u2014 \u5FEB\u7167\u8FD4\u56DE 0 \u4E2A\u5E73\u53F0";
    } else {
      engOk = true;
      engDetail = `\u8FD0\u884C\u4E2D \u2014 ${platformCount} \u5E73\u53F0, ${targetCount} \u76EE\u6807, simTime=${simTime}s`;
    }

    chain.push({
      hop: "gaeactor\u5F15\u64CE",
      ok: engOk,
      label: "\u4EFF\u771F\u5F15\u64CE",
      detail: engDetail,
    });

    const allOk = chain.every((h) => h.ok);

    return {
      mode: "LaViC",
      connected: true,
      baseUrl,
      chain,
      allOk,
      simulation: { launched: engOk, platformCount, targetCount, trackCount, gaeactorHealth, simTime },
      capabilities: capabilities ? Object.keys(capabilities) : null,
      diagnostic: allOk ? "\u5168\u94FE\u8DEF\u8FDE\u901A\uFF0C\u4EFF\u771F\u8FD0\u884C\u4E2D" : "\u94FE\u8DEF\u5B58\u5728\u65AD\u70B9 \u2014 gaeactor-cli \u53EF\u7528\u4F46\u5F15\u64CE\u672A\u8FD0\u884C",
      recommendation: allOk
        ? "\u4E00\u5207\u5C31\u7EEA\uFF0C\u53EF\u4EE5\u70B9\u51FB\u300C\u5F00\u59CB\u51B3\u7B56\u300D\u3002"
        : "\u8BF7\u901A\u8FC7 LaViC \u52A0\u8F7D\u5E76\u542F\u52A8\u4EFF\u771F\u60F3\u5B9A\u3002Docker \u73AF\u5883\u4E2D\u7528 exec \u6216 API \u89E6\u53D1\u3002",
      checks: {
        healthCheck: { ok: true, latencyMs: hcLatency },
        capabilities: capabilities != null,
        snapshot: { ok: snapshotOk, latencyMs: snapshotOk ? snapshotLatency : undefined, error: snapshotError ?? undefined },
        simulationLaunched: engOk,
        backend: gaeactorHealth,
      },
    };
  }

  async reconnectControlPlane(
    url: string,
    opts?: { mode?: string; hubManagerUrl?: string; recordSig?: string; wsUrl?: string; iffcode?: string },
  ) {
    assertV1Mode(opts?.mode);
    const endpoints = resolveV1Config({
      ...this.#config.controlPlane,
      mode: "v1",
      baseUrl: url,
      hubUrl: url,
      hubManagerUrl: opts?.hubManagerUrl,
      wsUrl: opts?.wsUrl,
      iffcode: opts?.iffcode,
    });
    const next = new LegacyV1ControlPlane({
      ...endpoints,
      recordSig: opts?.recordSig ?? "v1-session",
      requestTimeoutMs: this.#config.controlPlane.requestTimeoutMs,
    });
    const health = await next.healthCheck();
    if (!health.ok) {
      next.close();
      throw new Error(`V1_UNREACHABLE: ${health.error}`);
    }
    // Invalid configuration or an unreachable candidate never stops healthy sessions.
    await this.close();
    this.#replaceControlPlane(next);
    Object.assign(this.#config.controlPlane, endpoints, { mode: "v1", baseUrl: endpoints.hubUrl });
    return { mode: "LaViC-v1" as const, baseUrl: endpoints.hubUrl, hubManagerUrl: endpoints.hubManagerUrl, connected: true };
  }

  #requireScenario(recordSig: string): LoadedScenario {
    const scenario = this.#scenarios.get(recordSig);
    if (!scenario) {
      throw new Error(`scenario not loaded: ${recordSig}`);
    }

    return scenario;
  }

  #requireSession(recordSig: string): SessionState {
    const session = this.#sessions.get(recordSig);
    if (!session) {
      throw new Error(`session not found: ${recordSig}`);
    }

    return session;
  }

  #recordSlowDecisionOutput(input: {
    session: SessionState;
    tickId: number;
    traceId: string;
    startedAt: string;
    completedAt: string;
    durationMs: number;
    result: {
      proposals: Proposal[];
      reviewDecision: ReviewDecision | null;
    };
    maxRuntimeMs: number;
    timeoutBackoffMs: number;
  }) {
    const reviewDecision = input.result.reviewDecision;
    const approvedCommands = reviewDecision?.approvedCommands ?? [];
    const approvedActions = reviewDecision?.approvedActions ?? [];
    const rejectedActions = reviewDecision?.rejectedActions ?? [];
    const value = {
      status: "completed",
      traceId: input.traceId,
      tickId: input.tickId,
      startedAt: input.startedAt,
      completedAt: input.completedAt,
      durationMs: input.durationMs,
      maxRuntimeMs: input.maxRuntimeMs,
      timeoutBackoffMs: input.timeoutBackoffMs,
      proposalCount: input.result.proposals.length,
      approvedCommandCount: approvedCommands.length,
      approvedActionCount: approvedActions.length,
      rejectedActionCount: rejectedActions.length,
      proposals: input.result.proposals.map((proposal) => ({
        proposalId: proposal.proposalId,
        agentId: proposal.agentId,
        type: proposal.type,
        confidence: proposal.confidence,
        rationale: proposal.rationale,
        actionCount: proposal.actions.length,
        commandCount: proposal.commands.length,
        artifactCount: proposal.artifacts.length,
        commands: proposal.commands.map((command) => this.#summarizeCommand(command)),
        artifacts: proposal.artifacts,
      })),
      review: reviewDecision
        ? {
            approvedCommands: approvedCommands.map((command) => this.#summarizeCommand(command)),
            approvedActions,
            rejectedActions,
            notes: reviewDecision.notes,
          }
        : null,
    };

    input.session.blackboard.write("slowDecision", `tick_${input.tickId}`, value, {
      agentId: "runtime-manager",
    });
    input.session.blackboard.write("slowDecision", "latest", value, {
      agentId: "runtime-manager",
    });

    for (const command of approvedCommands) {
      const summary = this.#summarizeCommand(command);
      input.session.blackboard.write(
        "command",
        `slow_intent_${command.commandId}`,
        {
          ...summary,
          status: "approved_slow",
          origin: "slowDecision",
          traceId: input.traceId,
          tickId: input.tickId,
        },
        { agentId: "runtime-manager" },
      );
    }
  }

  #summarizeCommand(command: Proposal["commands"][number]) {
    const payload = command.payload as Record<string, unknown>;
    const payloadAgentId = payload.agent_id ?? payload.agentId;
    const payloadTargetId = payload.target_id ?? payload.targetId;
    return {
      commandId: command.commandId,
      name: command.name,
      action: payload.action ?? command.name,
      agentId:
        typeof payloadAgentId === "string"
          ? payloadAgentId
          : command.actor.actorId,
      targetId: typeof payloadTargetId === "string" ? payloadTargetId : undefined,
      payload,
    };
  }

  #extractPlanPatches(
    proposals: Array<{ artifacts?: Array<Record<string, unknown>>; agentId?: string }>,
  ): Array<{ authorAgentId?: string; reason?: string; ops?: Array<Record<string, unknown>> }> {
    const patches: Array<{ authorAgentId?: string; reason?: string; ops?: Array<Record<string, unknown>> }> = [];
    for (const p of proposals) {
      const artifacts = p.artifacts ?? [];
      for (const a of artifacts) {
        if (a.type === "mission_plan_patch" || a.type === "plan_patch") {
          patches.push({
            authorAgentId: p.agentId,
            reason: String(a.reason ?? a.reasoning ?? ""),
            ops: Array.isArray(a.ops) ? a.ops as Array<Record<string, unknown>> : [],
          });
        }
      }
    }
    return patches;
  }

  #snapshotHash(snapshot: RuntimeSnapshot): string {
    return createHash("sha256").update(JSON.stringify(snapshot)).digest("hex");
  }

  #pushSessionEvent(session: SessionState, event: RuntimeEvent) {
    session.recentEvents.unshift(event);
    session.recentEvents = session.recentEvents.slice(0, 50);
    this.#recordOodaEvent(session, event);
  }

  #emptyOodaEventState(): OodaEventState {
    return {
      counts: {
        observe: 0,
        orient: 0,
        decide: 0,
        act: 0,
      },
      latestByPhase: {},
      recent: [],
    };
  }

  #recordOodaEvent(session: SessionState, event: RuntimeEvent) {
    const summary = this.#normalizeOodaEvent(event);
    if (!summary) return;
    if (session.oodaEventState.recent.some((entry) => entry.eventId === summary.eventId)) {
      return;
    }
    session.oodaEventState.counts[summary.phase] += 1;
    session.oodaEventState.latestByPhase[summary.phase] = summary;
    session.oodaEventState.recent = [summary, ...session.oodaEventState.recent].slice(0, 50);
    session.oodaEventState.lastEventId = summary.eventId;
    session.oodaEventState.lastUpdatedAt = new Date().toISOString();
    session.blackboard.writeFact(
      "oodaEvents",
      this.#oodaBlackboardKey(summary),
      summary,
      { agentId: "runtime-manager" },
      { factType: "runtime.event", source: "runtime" },
    );
    session.blackboard.writeFact(
      "oodaState",
      "latest",
      session.oodaEventState,
      { agentId: "runtime-manager" },
      { factType: "runtime.event", source: "runtime" },
    );
  }

  #oodaBlackboardKey(summary: OodaEventSummary): string {
    const operation = (summary.operation ?? summary.type).toLowerCase().replace(/[^a-z0-9_-]+/g, "-") || "event";
    const actor = summary.agentId ?? "agent";
    const target = summary.targetId ?? summary.commandId ?? summary.eventId;
    return `${summary.phase}:${operation}:${actor}:${target}`;
  }

  #normalizeOodaEvent(event: RuntimeEvent): OodaEventSummary | undefined {
    const payload = this.#objectRecord(event.payload);
    const ooda = this.#objectRecord(payload.ooda);
    const phase = this.#oodaPhaseFrom(
      ooda.stage ??
        payload.oodaStage ??
        payload.ooda_phase ??
        payload.phase ??
        payload.stage ??
        payload.actionTypeOODA ??
        payload.action_type_ooda ??
        payload.eventType ??
        payload.eventTypeName ??
        event.type,
    );
    if (!phase) return undefined;
    const operation = this.#stringValue(
      ooda.operation ??
        payload.operation ??
        payload.eventTypeName ??
        payload.actionTypeOODA ??
        payload.action ??
        event.type,
    );
    const targetId = this.#stringValue(
      payload.targetId ??
        payload.target_id ??
        payload.entityId ??
        payload.fireSourceId ??
        payload.fire_source_id,
    );
    const agentId = this.#stringValue(
      payload.agentId ??
        payload.agent_id ??
        payload.sourceAgentId ??
        payload.detectedBy ??
        payload.sensorId,
    );
    const commandId = this.#stringValue(payload.commandId ?? payload.command_id);
    return {
      eventId: event.eventId,
      type: event.type,
      phase,
      operation,
      label: this.#oodaEventLabel(phase, operation, event.type),
      targetId,
      agentId,
      commandId,
      tickId: event.tickId,
      simTime: event.simTime,
      sourceSubsystem: event.source?.subsystem,
      payload,
    };
  }

  #oodaPhaseFrom(value: unknown): OodaPhase | undefined {
    const text = String(value ?? "").toLowerCase().replace(/[^a-z]/g, "");
    if (!text) return undefined;
    if (text === "o" || text.includes("observe") || text.includes("perceive") || text.includes("sense") || text.includes("detect")) {
      return "observe";
    }
    if (text.includes("targetdetected") || text.includes("targetupdated") || text.includes("targetremoved")) {
      return "observe";
    }
    if (text.includes("firesourcedetected") || text.includes("gaeactordetectionevent")) {
      return "observe";
    }
    if (text.includes("orient") || text.includes("assess") || text.includes("analy") || text.includes("classif")) {
      return "orient";
    }
    if (text.includes("act") || text.includes("dispatch") || text.includes("command") || text.includes("launch") || text.includes("control") || text.includes("fire")) {
      return "act";
    }
    if (text.includes("decide") || text.includes("decision") || text.includes("plan") || text.includes("select")) {
      return "decide";
    }
    return undefined;
  }

  #oodaEventLabel(phase: OodaPhase, operation: string | undefined, type: string): string {
    const phaseLabel = {
      observe: "Observe",
      orient: "Orient",
      decide: "Decide",
      act: "Act",
    }[phase];
    return operation ? `${phaseLabel} · ${operation}` : `${phaseLabel} · ${type}`;
  }

  #pushDecisionEvent(
    session: SessionState,
    input: {
      eventId: string;
      type: string;
      tickId: number;
      simTime: number;
      payload: Record<string, unknown>;
    },
  ) {
    this.#pushSessionEvent(session, {
      eventId: input.eventId,
      type: input.type,
      recordSig: session.recordSig,
      tickId: input.tickId,
      simTime: input.simTime,
      source: { subsystem: "runtime-agent" },
      payload: input.payload,
    });
  }

  #recordStoppedTick(input: {
    session: SessionState;
    scenario: LoadedScenario;
    snapshot: RuntimeSnapshot;
    reason: string;
  }) {
    const reviewDecision = {
      tickId: input.session.tickId,
      approvedActions: [],
      approvedCommands: [],
      rejectedActions: [],
      notes: [`Simulation stopped before LLM decision: ${input.reason}`],
    };
    const dispatchResult = {
      recordSig: input.session.recordSig,
      tickId: input.session.tickId,
      results: [],
    };
    const oodaTrace = buildOodaTrace({
      recordSig: input.session.recordSig,
      tickId: input.session.tickId,
      workflow: input.session.workflow,
      architecture: input.session.decisionStrategy.name,
      status: "stopped",
      reason: input.reason,
      snapshot: input.snapshot,
      scenario: input.scenario,
      proposals: [],
      reviewDecision,
      dispatchResult,
    });
    this.#recordOodaTrace(input.session, oodaTrace);
    appendTickHistory(input.session.tickHistory, {
      tickId: input.session.tickId,
      snapshot: input.snapshot,
      proposals: [],
      reviewDecision,
      dispatchResult,
      oodaTrace,
    });
    this.#pushDecisionEvent(input.session, {
      eventId: `evt_decision_stopped_${input.session.recordSig}_${input.session.tickId}`,
      type: "decision_stopped",
      tickId: input.session.tickId,
      simTime: input.snapshot.simTime,
      payload: {
        reason: input.reason,
        workflow: input.scenario.workflows.some(
          (workflow) => workflow.name === input.session.workflow,
        )
          ? input.session.workflow
          : null,
      },
    });
  }

  #recordIdleTick(input: {
    session: SessionState;
    scenario: LoadedScenario;
    snapshot: RuntimeSnapshot;
    reason: string;
  }) {
    const reviewDecision = {
      tickId: input.session.tickId,
      approvedActions: [],
      approvedCommands: [],
      rejectedActions: [],
      notes: [`No LLM decision: ${input.reason}`],
    };
    const dispatchResult = {
      recordSig: input.session.recordSig,
      tickId: input.session.tickId,
      results: [],
    };
    const oodaTrace = buildOodaTrace({
      recordSig: input.session.recordSig,
      tickId: input.session.tickId,
      workflow: input.session.workflow,
      architecture: input.session.decisionStrategy.name,
      status: "idle",
      reason: input.reason,
      snapshot: input.snapshot,
      scenario: input.scenario,
      proposals: [],
      reviewDecision,
      dispatchResult,
    });
    this.#recordOodaTrace(input.session, oodaTrace);
    appendTickHistory(input.session.tickHistory, {
      tickId: input.session.tickId,
      snapshot: input.snapshot,
      proposals: [],
      reviewDecision,
      dispatchResult,
      oodaTrace,
    });
  }

  #recordOodaTrace(session: SessionState, trace: OodaTraceRecord) {
    this.#logger.info(
      summarizeOodaTraceForLog(trace),
      "runtime non-decision ooda trace recorded",
    );
    for (const diagnostic of trace.diagnostics) {
      if (diagnostic.severity === "info") continue;
      const level = diagnostic.severity === "error" ? "error" : "warn";
      this.#logger[level](
        {
          traceId: trace.traceId,
          recordSig: trace.recordSig,
          tickId: trace.tickId,
          code: diagnostic.code,
          details: diagnostic.details,
        },
        diagnostic.message,
      );
    }
    session.blackboard.write(
      "decisionTrace",
      trace.traceId,
      trace,
      { agentId: "runtime-manager" },
    );
    session.blackboard.write(
      "decisionTrace",
      "ooda_latest",
      trace,
      { agentId: "runtime-manager" },
    );
    void this.#audit.write({
      ts: new Date().toISOString(),
      kind: "ooda_trace",
      ...trace,
    }).catch((error) => {
      this.#logger.debug(
        { err: error, traceId: trace.traceId },
        "failed to write idle ooda trace audit log",
      );
    });
  }

  #markSessionStopped(session: SessionState, reason: string) {
    if (session.status === "stopped") {
      return;
    }

    session.scheduler?.stop();
    session.todoScheduler?.stop();
    session.todoSchedulerActive = false;
    session.unsubscribe?.();
    session.status = "stopped";
    session.decisionMode = "stopped";
    session.decisionPhase = "stopped";
    session.health = "stopped";
    this.#logger.info(
      {
        recordSig: session.recordSig,
        tickId: session.tickId,
        reason,
      },
      "runtime session stopped; LLM decisions disabled",
    );
    this.#pushDecisionEvent(session, {
      eventId: `evt_runtime_agent_stopped_${session.recordSig}_${session.tickId}`,
      type: "runtime_agent_stopped",
      tickId: session.tickId,
      simTime: session.lastSnapshot?.simTime ?? 0,
      payload: {
        reason,
      },
    });
  }

  #findStoppedReasonFromEvent(event: RuntimeEvent): string | null {
    return this.#simulationDetector.findStoppedReasonFromRecord({
      type: event.type,
      ...event.payload,
    });
  }

  #reviewPayload(reviewDecision: ReviewDecision): Record<string, unknown> {
    return {
      approvedCommands: reviewDecision.approvedCommands.map((command) => ({
        commandId: command.commandId,
        name: command.name,
      })),
      approvedActions: reviewDecision.approvedActions.map((action) => ({
        commandId: action.commandId,
        type: action.type,
      })),
      rejectedActions: reviewDecision.rejectedActions,
      notes: reviewDecision.notes,
    };
  }

  async initializeScenario(input: { recordSig: string }) {
    const scenario = this.#requireScenario(input.recordSig);
    const snapshot = await this.#controlPlane.getSnapshot({
      recordSig: input.recordSig,
      view: "compact",
    });

    const { InitModule } = await import("./init-module.js");
    const { buildInitLlmRunner } = await import("../llm/init-runner.js");

    const runner = buildInitLlmRunner(this.#llmProvider);
    const initMod = new InitModule(this.#config.workspaces.root, runner);

    return initMod.initialize(scenario, snapshot);
  }
}
