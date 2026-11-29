import { createHash } from "node:crypto";

import {
  agentCommandSchema,
  agentCommandValidationResultSchema,
  commandEventSchema,
  commandStatusSchema,
  executorCatalogResponseSchema,
  executorContractSchema,
  type AgentCommand,
  type AgentCommandValidationResult,
  type CommandError,
  type CommandEvent,
  type CommandState,
  type CommandStatus,
  type ExecutorCatalogItem,
  type ExecutorCatalogResponse,
  type ExecutorContract,
} from "./schema.js";
import type { HubBaseUrlResolver } from "../hub/endpoint-resolver.js";

type AgentCommandServiceConfig = {
  engineBaseUrl?: string;
  engineBaseUrlResolver?: HubBaseUrlResolver;
  timeoutMs: number;
  now?: () => Date;
};

type LedgerEntry = CommandStatus & {
  events: CommandEvent[];
  legacyRequestBody?: Record<string, unknown>;
};

type DispatchPlan = NonNullable<AgentCommandValidationResult["dispatchPlan"]>;

const TERMINAL_STATES = new Set<CommandState>([
  "succeeded",
  "failed",
  "rejected",
  "timeout",
  "cancelled",
]);

const STATE_RANK: Record<CommandState, number> = {
  received: 0,
  validated: 1,
  normalized: 2,
  dispatching: 3,
  dynamics_accepted: 4,
  launch_started: 5,
  running: 6,
  projectile_terminal: 7,
  target_effect: 8,
  succeeded: 9,
  failed: 9,
  rejected: 9,
  timeout: 9,
  cancelled: 9,
};

const BUILTIN_CONTRACTS: ExecutorContract[] = [
  {
    contractId: "contract.uavctbr.point_flight.v1",
    contractVersion: 1,
    executorId: "exec.uavctbr.point_flight",
    name: "Point flight",
    agentId: "10001",
    agentType: "UAVCTBR",
    actionKeyword: "uavctbr_point_flight",
    dynKeyword: "UAVCTBR",
    dynMode: 20,
    dispatch: {
      kind: "direct",
      directCapable: true,
      legacyFallback: false,
    },
    invocation: {
      kind: "repeatable",
      idempotency: "replace_latest",
      concurrency: "exclusive_per_agent",
      cooldownMs: 0,
      maxInvocations: null,
      requiresCompletionBeforeNext: false,
      retryPolicy: {
        agentMayRetry: true,
        retryRequiresNewCommandId: false,
      },
    },
    paramSchema: {
      type: "object",
      additionalProperties: false,
      required: ["point_lon", "point_lat", "point_hgt"],
      properties: {
        point_lon: { type: "number", minimum: -180, maximum: 180 },
        point_lat: { type: "number", minimum: -90, maximum: 90 },
        point_hgt: { type: "number", minimum: 0 },
      },
    },
    paramMapping: {
      normalizedFields: ["point_lon", "point_lat", "point_hgt"],
      orderedParams: ["point_lon", "point_lat", "point_hgt"],
    },
    resourceBinding: {
      scope: "agent",
      resourceIds: ["agent:10001"],
      lockPolicy: "exclusive",
    },
    preconditions: ["agent.alive == true"],
    effects: [{ type: "mode_change", target: "UAVCTBR", mode: 20 }],
    successCriteria: {
      type: "state_or_event",
      events: ["mode_changed"],
      timeoutMs: 5000,
    },
    riskLevel: "medium",
    requiresApproval: false,
    source: { type: "builtin_mock_contract" },
  },
  {
    contractId: "contract.legacy.mixed_params.v1",
    contractVersion: 1,
    executorId: "exec.legacy.mixed_params",
    name: "Legacy mixed params",
    agentId: "plane-1",
    agentType: "LEGACY",
    actionKeyword: "SET_MIXED_PARAMS",
    dispatch: {
      kind: "legacy_poi_cmd",
      directCapable: false,
      legacyFallback: true,
    },
    invocation: {
      kind: "script_only",
      idempotency: "replace_latest",
      concurrency: "exclusive_per_agent",
      cooldownMs: 0,
      maxInvocations: null,
      requiresCompletionBeforeNext: false,
      retryPolicy: {
        agentMayRetry: true,
        retryRequiresNewCommandId: false,
      },
    },
    paramSchema: {
      type: "object",
      additionalProperties: false,
      required: ["speed", "count", "mode", "tags", "blob", "pos", "loc", "wps"],
      properties: {
        speed: { type: "number" },
        count: { type: "integer" },
        mode: { type: "string", enum: ["attack", "observe", "standby"] },
        tags: { type: "array", items: { type: "string" } },
        blob: { type: "string", contentEncoding: "base64" },
        pos: {
          type: "object",
          additionalProperties: false,
          required: ["x", "y", "z"],
          properties: {
            x: { type: "number" },
            y: { type: "number" },
            z: { type: "number" },
          },
        },
        loc: {
          type: "object",
          additionalProperties: false,
          required: ["lon", "lat", "hgt"],
          properties: {
            lon: { type: "number" },
            lat: { type: "number" },
            hgt: { type: "number" },
          },
          lavicType: "Location",
        },
        wps: {
          type: "array",
          lavicType: "Waypoints",
          items: {
            type: "object",
            additionalProperties: false,
            required: ["lon", "lat", "hgt"],
            properties: {
              lon: { type: "number" },
              lat: { type: "number" },
              hgt: { type: "number" },
            },
          },
        },
      },
    },
    paramMapping: {
      normalizedFields: ["speed", "count", "mode", "tags", "blob", "pos", "loc", "wps"],
      orderedParams: ["speed", "count", "mode", "tags", "blob", "pos", "loc", "wps"],
      legacyAxnVarsFields: ["speed", "count", "mode", "tags", "blob", "pos", "loc", "wps"],
    },
    resourceBinding: {
      scope: "agent",
      resourceIds: ["agent:plane-1"],
      lockPolicy: "exclusive",
    },
    preconditions: ["agent.alive == true"],
    effects: [],
    successCriteria: {
      type: "legacy_ack",
      timeoutMs: 5000,
    },
    riskLevel: "medium",
    requiresApproval: false,
    source: { type: "builtin_legacy_bridge_contract" },
  },
  {
    contractId: "contract.legacy.launch.v1",
    contractVersion: 1,
    executorId: "exec.legacy.launch",
    name: "Legacy launch",
    agentId: "plane-1",
    agentType: "LEGACY",
    actionKeyword: "wTWpSCUl",
    dispatch: {
      kind: "legacy_poi_cmd",
      directCapable: false,
      legacyFallback: true,
    },
    invocation: {
      kind: "one_shot",
      idempotency: "non_idempotent",
      concurrency: "exclusive_per_agent",
      cooldownMs: 0,
      maxInvocations: 1,
      requiresCompletionBeforeNext: true,
      retryPolicy: {
        agentMayRetry: false,
        retryRequiresNewCommandId: true,
      },
    },
    paramSchema: {
      type: "object",
      additionalProperties: false,
      required: ["targetId", "LaunchWpk", "Location"],
      properties: {
        targetId: { type: "string" },
        LaunchWpk: { type: "string" },
        Location: {
          type: "object",
          additionalProperties: false,
          required: ["lon", "lat", "hgt"],
          properties: {
            lon: { type: "number" },
            lat: { type: "number" },
            hgt: { type: "number" },
          },
          lavicType: "Location",
        },
      },
    },
    paramMapping: {
      normalizedFields: ["targetId", "LaunchWpk", "Location"],
      orderedParams: ["targetId", "LaunchWpk", "Location"],
      legacyAxnVarsFields: ["targetId", "LaunchWpk", "Location"],
    },
    resourceBinding: {
      scope: "agent",
      resourceIds: ["agent:plane-1"],
      lockPolicy: "exclusive",
    },
    preconditions: ["agent.alive == true"],
    effects: [{ type: "munition", effect: "consume", amount: 1 }],
    successCriteria: {
      type: "legacy_ack_or_event",
      events: ["launch_completed"],
      timeoutMs: 5000,
    },
    riskLevel: "high",
    requiresApproval: true,
    source: { type: "builtin_legacy_bridge_contract" },
  },
];

export class AgentCommandService {
  #contracts = new Map<string, ExecutorContract>();
  #ledger = new Map<string, LedgerEntry>();
  #config: AgentCommandServiceConfig;

  constructor(config: AgentCommandServiceConfig) {
    this.#config = config;
    for (const contract of BUILTIN_CONTRACTS) {
      this.#contracts.set(contract.executorId, contract);
    }
  }

  async listExecutors(input: {
    agentId?: string;
    scope?: "available" | "all";
    view?: "flat" | "tree";
    requireEngine?: boolean;
  } = {}): Promise<ExecutorCatalogResponse> {
    const view = input.view ?? "flat";
    const engineCatalog = await this.#tryGetEngineCatalog(input, view);
    if (engineCatalog) {
      return engineCatalog;
    }
    if (input.requireEngine) {
      throw new Error("UPSTREAM_UNAVAILABLE: engine action catalog is unavailable");
    }

    const allExecutors = Array.from(this.#contracts.values())
      .map((contract) => this.#catalogItemFromContract(contract))
      .filter((item) => !input.agentId || item.agentId === input.agentId)
      .filter((item) => input.scope !== "available" || item.availability.available);

    const catalogVersion = this.#catalogVersion(allExecutors);
    if (view === "tree") {
      return {
        catalogVersion,
        etag: catalogVersion,
        view,
        nodes: [
          {
            categoryId: "agent.executors",
            name: "Agent executors",
            children: allExecutors,
          },
        ],
      };
    }

    return {
      catalogVersion,
      etag: catalogVersion,
      view,
      executors: allExecutors,
    };
  }

  async getContract(executorId: string, requireEngine = false): Promise<ExecutorContract | undefined> {
    const engineContract = await this.#tryGetJson<ExecutorContract>(
      `/AgentExecutors/${encodeURIComponent(executorId)}/contract`,
    );
    if (engineContract && typeof engineContract === "object") {
      const parsed = executorContractSchema.safeParse(engineContract);
      if (parsed.success) {
        return parsed.data;
      }
    }
    if (requireEngine) return undefined;
    return this.#contracts.get(executorId);
  }

  async validateCommand(input: unknown, options: { requireEngine?: boolean; credential?: string } = {}): Promise<AgentCommandValidationResult> {
    const parsed = agentCommandSchema.safeParse(input);
    if (!parsed.success) {
      return {
        valid: false,
        commandId: commandIdFromUnknown(input),
        normalizedParams: {},
        orderedParams: [],
        errors: parsed.error.issues.map((issue) => ({
          code: "schema_invalid",
          message: issue.message,
          path: issue.path.map(pathKey),
        })),
      };
    }

    const command = parsed.data;
    const contract = await this.getContract(command.executorId, options.requireEngine);
    if (!contract) {
      return {
        valid: false,
        commandId: command.commandId,
        normalizedParams: {},
        orderedParams: [],
        errors: [
          {
            code: "executor_not_found",
            message: `Executor "${command.executorId}" was not found`,
            path: ["executorId"],
          },
        ],
      };
    }

    if (command.contractId && command.contractId !== contract.contractId) {
      return {
        valid: false,
        commandId: command.commandId,
        contractId: contract.contractId,
        normalizedParams: {},
        orderedParams: [],
        errors: [
          {
            code: "contract_mismatch",
            message: `Command contractId "${command.contractId}" does not match "${contract.contractId}"`,
            path: ["contractId"],
          },
        ],
      };
    }
    if (
      command.contractDigest &&
      contract.contractDigest &&
      command.contractDigest !== contract.contractDigest
    ) {
      return {
        valid: false,
        commandId: command.commandId,
        contractId: contract.contractId,
        contractDigest: contract.contractDigest,
        normalizedParams: {},
        orderedParams: [],
        errors: [{
          code: "contract_stale",
          message: `Command contractDigest "${command.contractDigest}" does not match current "${contract.contractDigest}"`,
          path: ["contractDigest"],
        }],
      };
    }
    if ((contract.contractErrors?.length ?? 0) > 0) {
      return {
        valid: false,
        commandId: command.commandId,
        contractId: contract.contractId,
        contractDigest: contract.contractDigest,
        normalizedParams: {},
        orderedParams: [],
        errors: [{
          code: "contract_invalid",
          message: `Executor "${command.executorId}" has an invalid parameter contract`,
          path: ["executorId"],
          details: { contractErrors: contract.contractErrors },
        }],
      };
    }

    if (contract.requiresApproval && command.approval?.approved !== true) {
      return {
        valid: false,
        commandId: command.commandId,
        contractId: contract.contractId,
        normalizedParams: {},
        orderedParams: [],
        dispatchPlan: this.#dispatchPlanForContract(contract),
        errors: [
          {
            code: "approval_required",
            message: `Executor "${command.executorId}" requires explicit approval`,
            path: ["approval"],
          },
        ],
      };
    }

    const requestParams = this.#normalizeParams(command.params, contract);
    const requestSchema = contract.requestSchema ?? contract.paramSchema;
    const schemaErrors = validateJsonLikeSchema(requestSchema, requestParams);
    const engineBaseUrl = this.#engineBaseUrl();
    const errors = schemaErrors.filter((error) =>
      !isEngineResolvedLaunchParameterError(command, contract, error, Boolean(engineBaseUrl))
    );
    const localValidation: AgentCommandValidationResult = {
      valid: errors.length === 0,
      commandId: command.commandId,
      contractId: contract.contractId,
      contractDigest: contract.contractDigest,
      requestParams,
      normalizedParams: requestParams,
      orderedParams: this.#orderedParams(contract, requestParams),
      dispatchPlan: this.#dispatchPlanForContract(contract),
      errors,
    };
    if (!localValidation.valid || !engineBaseUrl) {
      return localValidation;
    }

    const response = await this.#postJson("/AgentCommand/validate", {
      ...command,
      contractId: contract.contractId,
      contractDigest: contract.contractDigest,
      // The engine owns live resolution and execution normalization. Always
      // send semantic request parameters, never the output of a previous
      // validation pass.
      params: command.params,
    }, options.credential).catch((error: unknown) => ({
      ok: false,
      status: 503,
      body: { error: error instanceof Error ? error.message : String(error) },
    }));
    if (!response.ok) {
      return {
        ...localValidation,
        valid: false,
        errors: [{
          code: "upstream_unavailable",
          message: `engine /AgentCommand/validate failed with ${response.status}`,
          path: [],
          details: objectRecord(response.body),
        }],
      };
    }

    const engineValidation = agentCommandValidationResultSchema.safeParse(response.body);
    if (!engineValidation.success) {
      return {
        ...localValidation,
        valid: false,
        errors: [{
          code: "upstream_invalid_response",
          message: "engine /AgentCommand/validate returned an invalid response",
          path: [],
          details: { issues: engineValidation.error.issues },
        }],
      };
    }
    return engineValidation.data;
  }

  async submitCommand(input: unknown, options: { requireEngine?: boolean; credential?: string } = {}): Promise<CommandStatus> {
    const parsed = agentCommandSchema.safeParse(input);
    if (!parsed.success) {
      const status: CommandStatus = {
        accepted: false,
        commandId: commandIdFromUnknown(input),
        state: "rejected",
        message: "command schema invalid",
        errors: parsed.error.issues.map((issue) => ({
          code: "schema_invalid",
          message: issue.message,
          path: issue.path.map(pathKey),
        })),
      };
      this.#recordRejectedStatus(status);
      return status;
    }

    const command = parsed.data;
    const existing = this.#ledger.get(command.commandId);
    if (existing && !options.requireEngine) {
      return publicStatus(existing);
    }

    const validation = await this.validateCommand(command, options);
    if (!validation.valid || !validation.dispatchPlan) {
      const status: CommandStatus = {
        accepted: false,
        commandId: command.commandId,
        taskGoalId: command.taskGoalId,
        executorId: command.executorId,
        contractId: validation.contractId,
        contractDigest: validation.contractDigest,
        state: "rejected",
        message: "command validation failed",
        requestParams: validation.requestParams,
        resolvedParams: validation.resolvedParams,
        executionParams: validation.executionParams,
        normalizedParams: validation.normalizedParams,
        orderedParams: validation.orderedParams,
        dispatchPlan: validation.dispatchPlan,
        errors: validation.errors,
      };
      this.#recordRejectedStatus(status);
      return status;
    }

    const contract = (await this.getContract(command.executorId, options.requireEngine))!;
    if (options.requireEngine && validation.dispatchPlan.adapter !== "AgentDirectAdapter") {
      const status: CommandStatus = {
        accepted: false,
        commandId: command.commandId,
        taskGoalId: command.taskGoalId,
        executorId: command.executorId,
        contractId: validation.contractId,
        contractDigest: validation.contractDigest,
        state: "rejected",
        message: "active gateway commands require the durable engine command protocol",
        errors: [{ code: "active_legacy_dispatch_denied", message: "legacy /PoiCmd dispatch is not allowed on SimulationGateway v1", path: ["executorId"] }],
      };
      return status;
    }
    const entry: LedgerEntry = {
      accepted: false,
      commandId: command.commandId,
      taskGoalId: command.taskGoalId,
      executorId: command.executorId,
      contractId: validation.contractId,
      contractDigest: validation.contractDigest,
      state: "received",
      message: "command received",
      requestParams: validation.requestParams,
      resolvedParams: validation.resolvedParams,
      executionParams: validation.executionParams,
      normalizedParams: validation.normalizedParams,
      orderedParams: validation.orderedParams,
      dispatchPlan: validation.dispatchPlan,
      errors: [],
      events: [],
    };
    this.#ledger.set(command.commandId, entry);
    this.#transition(entry, "received", "command received");
    this.#transition(entry, "validated", "command validated");
    this.#transition(entry, "normalized", "command normalized");

    if (command.dryRun) {
      entry.accepted = true;
      entry.message = "dry-run command validated";
      return publicStatus(entry);
    }

    this.#transition(entry, "dispatching", "dispatching command to engine");
    const dispatchResult = await this.#dispatch(command, contract, validation, options.credential, options.requireEngine === true);
    if (dispatchResult.ok) {
      this.#transition(entry, dispatchResult.state, dispatchResult.message);
      entry.accepted = true;
      entry.message = dispatchResult.message;
      if (dispatchResult.legacyRequestBody) {
        entry.legacyRequestBody = dispatchResult.legacyRequestBody;
      }
      return publicStatus(entry);
    }

    entry.accepted = false;
    entry.errors = dispatchResult.errors;
    entry.message = dispatchResult.message;
    this.#transition(entry, "failed", dispatchResult.message, dispatchResult.errors[0]);
    return publicStatus(entry);
  }

  async getStatus(commandId: string): Promise<CommandStatus | undefined> {
    const upstream = await this.#tryGetJson<unknown>(
      `/AgentCommand/${encodeURIComponent(commandId)}`,
    );
    const parsed = commandStatusSchema.safeParse(upstream);
    if (
      parsed.success &&
      !parsed.data.errors.some((error) => error.code === "command_not_found")
    ) {
      return parsed.data;
    }
    const entry = this.#ledger.get(commandId);
    return entry ? publicStatus(entry) : undefined;
  }

  async getAuthoritativeStatus(commandId: string, credential?: string): Promise<CommandStatus | undefined> {
    const upstream = await this.#tryGetJson<unknown>(
      `/AgentCommand/${encodeURIComponent(commandId)}`,
      credential,
    );
    const parsed = commandStatusSchema.safeParse(upstream);
    return parsed.success && !parsed.data.errors.some((error) => error.code === "command_not_found")
      ? parsed.data
      : undefined;
  }

  async getEvents(commandId: string): Promise<CommandEvent[] | undefined> {
    const upstream = await this.#tryGetJson<unknown>(
      `/AgentCommand/${encodeURIComponent(commandId)}/events`,
    );
    const upstreamRecord = objectRecord(upstream);
    if (Array.isArray(upstreamRecord?.events)) {
      const parsed = commandEventSchema.array().safeParse(upstreamRecord.events);
      if (parsed.success && (parsed.data.length > 0 || !this.#ledger.has(commandId))) {
        return parsed.data;
      }
    }
    return this.#ledger.get(commandId)?.events.map((event) => ({ ...event }));
  }

  async getAuthoritativeEvents(commandId: string, credential?: string): Promise<CommandEvent[] | undefined> {
    const upstream = await this.#tryGetJson<unknown>(
      `/AgentCommand/${encodeURIComponent(commandId)}/events`,
      credential,
    );
    const record = objectRecord(upstream);
    if (!Array.isArray(record?.events)) return undefined;
    const parsed = commandEventSchema.array().safeParse(record.events);
    return parsed.success ? parsed.data : undefined;
  }

  async postEngineCommandOperation(commandId: string, operation: "retire-if-absent" | "settle", body: Record<string, unknown>, credential?: string) {
    return this.#postJson(`/AgentCommand/${encodeURIComponent(commandId)}/${operation}`, body, credential);
  }

  async postEngineRuntimeControl(data: Record<string, unknown>, credential?: string) {
    return this.#postJson("/RuntimeControl", { data }, credential);
  }

  isTerminal(commandId: string): boolean {
    const entry = this.#ledger.get(commandId);
    return entry ? TERMINAL_STATES.has(entry.state) : false;
  }

  #catalogItemFromContract(contract: ExecutorContract): ExecutorCatalogItem {
    return {
      executorId: contract.executorId,
      name: contract.name,
      agentId: contract.agentId,
      agentInstanceId: contract.agentInstanceId,
      agentName: contract.agentName,
      agentNameI18n: contract.agentNameI18n,
      agentType: contract.agentType,
      actionKeyword: contract.actionKeyword,
      availability: {
        available: true,
        reason: null,
      },
      invocationKind: contract.invocation.kind,
      riskLevel: contract.riskLevel,
      contractRef: contract.contractId,
      contractDigest: contract.contractDigest,
    };
  }

  #normalizeParams(params: Record<string, unknown>, contract: ExecutorContract): Record<string, unknown> {
    const flattened = flattenNestedParams(params);
    const requestSchema = contract.requestSchema ?? contract.paramSchema;
    const fields = schemaPropertyNames(requestSchema);
    if (fields.length === 0) {
      return withoutUndefined(flattened);
    }

    const normalized: Record<string, unknown> = {};
    for (const field of fields) {
      if (flattened[field] !== undefined) {
        normalized[field] = flattened[field];
      }
    }
    for (const [key, value] of Object.entries(flattened)) {
      if (!(key in normalized)) {
        normalized[key] = value;
      }
    }
    const properties = objectRecord(requestSchema.properties) ?? {};
    for (const [field, rawSchema] of Object.entries(properties)) {
      if (normalized[field] !== undefined) continue;
      const fieldSchema = objectRecord(rawSchema);
      if (fieldSchema?.default !== undefined) {
        normalized[field] = fieldSchema.default;
      }
    }
    return withoutUndefined(normalized);
  }

  #orderedParams(
    contract: ExecutorContract,
    normalizedParams: Record<string, unknown>,
  ): unknown[] {
    return contract.paramMapping.orderedParams.map((field) => normalizedParams[field]);
  }

  #dispatchPlanForContract(contract: ExecutorContract): DispatchPlan {
    const legacy = contract.dispatch.kind === "legacy_poi_cmd" ||
      contract.invocation.kind === "script_only";
    return {
      adapter: legacy ? "LegacyPoiCmdAdapter" : "AgentDirectAdapter",
      engineEndpoint: legacy ? "/PoiCmd" : "/AgentCommand",
    };
  }

  async #dispatch(
    command: AgentCommand,
    contract: ExecutorContract,
    validation: AgentCommandValidationResult,
    credential?: string,
    authoritativeOnly = false,
  ): Promise<
    | { ok: true; state: CommandState; message: string; legacyRequestBody?: Record<string, unknown> }
    | { ok: false; message: string; errors: CommandError[] }
  > {
    if (validation.dispatchPlan?.adapter === "LegacyPoiCmdAdapter") {
      const legacyRequestBody = buildLegacyPoiCmdBody(command, contract, validation.normalizedParams);
      const response = await this.#postJson("/PoiCmd", legacyRequestBody, credential);
      if (!response.ok) {
        return {
          ok: false,
          message: `legacy /PoiCmd dispatch failed with ${response.status}`,
          errors: [
            {
              code: "upstream_unavailable",
              message: `legacy /PoiCmd dispatch failed with ${response.status}`,
              path: [],
              details: { body: response.body },
            },
          ],
        };
      }
      return {
        ok: true,
        state: stateFromEngineBody(response.body) ?? "dynamics_accepted",
        message: "command accepted by legacy /PoiCmd bridge",
        legacyRequestBody,
      };
    }

    const response = await this.#postJson("/AgentCommand", {
      ...command,
      contractId: contract.contractId,
      contractDigest: contract.contractDigest,
      // Submit the original semantic request. gaeactor-hub resolves live
      // targets atomically with dispatch and rebuilds execution parameters.
      params: command.params,
    }, credential);
    if (!response.ok) {
      return {
        ok: false,
        message: `engine /AgentCommand dispatch failed with ${response.status}`,
        errors: [
          {
            code: "upstream_unavailable",
            message: `engine /AgentCommand dispatch failed with ${response.status}`,
            path: [],
            details: { body: response.body },
          },
        ],
      };
    }
    const engineStatus = commandStatusSchema.safeParse(response.body);
    if (engineStatus.success) {
      const status = engineStatus.data;
      if (!status.accepted || TERMINAL_STATES.has(status.state) && status.state !== "succeeded") {
        const errors = status.errors.length > 0
          ? status.errors
          : [{
              code: "engine_rejected",
              message: status.message ?? `engine command ended in ${status.state}`,
              path: [],
            }];
        return {
          ok: false,
          message: status.message ?? `engine command ended in ${status.state}`,
          errors,
        };
      }
      return {
        ok: true,
        state: status.state,
        message: status.message ?? "command accepted by engine",
      };
    }
    if (authoritativeOnly) {
      return {
        ok: false,
        message: "engine /AgentCommand returned an invalid authoritative status",
        errors: [{ code: "upstream_invalid_response", message: "engine command response did not match the command status contract", path: [] }],
      };
    }
    return {
      ok: true,
      state: stateFromEngineBody(response.body) ?? "dynamics_accepted",
      message: "command accepted by engine",
    };
  }

  #recordRejectedStatus(status: CommandStatus): void {
    const entry: LedgerEntry = {
      ...status,
      events: [],
    };
    this.#ledger.set(status.commandId, entry);
    this.#transition(entry, "rejected", status.message, status.errors[0]);
  }

  #transition(
    entry: LedgerEntry,
    state: CommandState,
    reason?: string,
    error?: CommandError,
  ): void {
    if (STATE_RANK[state] < STATE_RANK[entry.state]) {
      return;
    }
    entry.state = state;
    entry.events.push({
      commandId: entry.commandId,
      taskGoalId: entry.taskGoalId,
      state,
      timestamp: (this.#config.now?.() ?? new Date()).toISOString(),
      reason,
      error,
    });
  }

  async #tryGetEngineCatalog(
    input: { agentId?: string; scope?: "available" | "all" },
    view: "flat" | "tree",
  ): Promise<ExecutorCatalogResponse | undefined> {
    const search = new URLSearchParams();
    if (input.agentId) search.set("agentId", input.agentId);
    if (input.scope) search.set("scope", input.scope);
    search.set("view", view);
    const suffix = search.size > 0 ? `?${search.toString()}` : "";
    const payload = await this.#tryGetJson<ExecutorCatalogResponse>(`/AgentExecutors${suffix}`);
    if (!payload || typeof payload !== "object") {
      return undefined;
    }
    const parsed = executorCatalogResponseSchema.safeParse(payload);
    if (parsed.success) {
      const items = (parsed.data.executors ?? parsed.data.nodes?.flatMap((node) => node.children) ?? [])
        .filter((item) => !input.agentId || item.agentId === input.agentId)
        .filter((item) => input.scope !== "available" || item.availability.available);
      if (view === "tree") {
        return {
          catalogVersion: parsed.data.catalogVersion,
          etag: parsed.data.etag,
          view,
          nodes: [{
            categoryId: "agent.executors",
            name: "Agent executors",
            children: items,
          }],
        };
      }
      return {
        catalogVersion: parsed.data.catalogVersion,
        etag: parsed.data.etag,
        view,
        executors: items,
      };
    }
    return undefined;
  }

  async #tryGetJson<T>(pathName: string, credential?: string): Promise<T | undefined> {
    const response = await this.#requestJson(pathName, { method: "GET" }, credential).catch(() => undefined);
    return response?.ok ? response.body as T : undefined;
  }

  async #postJson(
    pathName: string,
    body: Record<string, unknown>,
    credential?: string,
  ): Promise<{ ok: boolean; status: number; body: unknown }> {
    return this.#requestJson(pathName, {
      method: "POST",
      body: JSON.stringify(body),
    }, credential);
  }

  async #requestJson(
    pathName: string,
    init: RequestInit,
    credential?: string,
  ): Promise<{ ok: boolean; status: number; body: unknown }> {
    const engineBaseUrl = this.#engineBaseUrl();
    if (!engineBaseUrl) {
      return { ok: false, status: 503, body: { error: "engine_base_url_missing" } };
    }
    const url = new URL(pathName, engineBaseUrl);
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), this.#config.timeoutMs);
    try {
      const response = await fetch(url, {
        ...init,
        headers: {
          "content-type": "application/json",
          ...(credential ? { authorization: `Bearer ${credential}` } : {}),
          ...(init.headers ?? {}),
        },
        signal: controller.signal,
      });
      const text = await response.text();
      let body: unknown = {};
      if (text) {
        try {
          body = JSON.parse(text);
        } catch {
          body = { raw: text };
        }
      }
      return { ok: response.ok, status: response.status, body };
    } finally {
      clearTimeout(timeout);
    }
  }

  #engineBaseUrl(): string | undefined {
    return this.#config.engineBaseUrlResolver?.currentBaseUrl() ?? this.#config.engineBaseUrl;
  }

  #catalogVersion(items: ExecutorCatalogItem[]): string {
    const digest = createHash("sha1")
      .update(items.map((item) =>
        `${item.executorId}:${item.contractRef}:${item.contractDigest ?? "legacy"}`
      ).sort().join("|"))
      .digest("hex")
      .slice(0, 12);
    return `builtin-${digest}`;
  }
}

export function buildLegacyPoiCmdBody(
  command: AgentCommand,
  contract: ExecutorContract,
  normalizedParams: Record<string, unknown>,
): Record<string, unknown> {
  const fields = contract.paramMapping.legacyAxnVarsFields ??
    contract.paramMapping.orderedParams ??
    schemaPropertyNames(contract.paramSchema);
  const properties = objectRecord(contract.paramSchema.properties) ?? {};
  const legacyParams: Record<string, unknown> = {};
  for (const field of fields) {
    if (normalizedParams[field] === undefined) continue;
    legacyParams[field] = legacyValueForSchema(normalizedParams[field], objectRecord(properties[field]));
  }

  const agentId = command.agentId ?? contract.agentId ?? "runtime-agent";
  return {
    ...(command.traceId ? { traceId: command.traceId } : {}),
    agentId,
    parameters: [
      {
        axnKeyword: contract.actionKeyword,
        axnVars: [JSON.stringify(legacyParams)],
      },
    ],
  };
}

function validateJsonLikeSchema(
  schema: Record<string, unknown>,
  value: unknown,
  path: Array<string | number> = [],
): CommandError[] {
  if (!schema || Object.keys(schema).length === 0) {
    return [];
  }

  const errors: CommandError[] = [];
  const expectedType = stringValue(schema.type);
  const actualType = jsonType(value);
  if (expectedType && !typeMatches(expectedType, value, actualType)) {
    errors.push({
      code: "parameter_invalid",
      message: `Expected ${expectedType}, got ${actualType}`,
      path,
    });
    return errors;
  }

  const enumValues = Array.isArray(schema.enum) ? schema.enum : undefined;
  if (enumValues && !enumValues.includes(value)) {
    errors.push({
      code: "parameter_invalid",
      message: `Value must be one of ${enumValues.map(String).join(", ")}`,
      path,
    });
  }

  if (typeof value === "number") {
    const minimum = numberValue(schema.minimum);
    const maximum = numberValue(schema.maximum);
    if (minimum !== undefined && value < minimum) {
      errors.push({
        code: "parameter_invalid",
        message: `Value must be >= ${minimum}`,
        path,
      });
    }
    if (maximum !== undefined && value > maximum) {
      errors.push({
        code: "parameter_invalid",
        message: `Value must be <= ${maximum}`,
        path,
      });
    }
  }

  if (expectedType === "string" && schema.contentEncoding === "base64") {
    const text = typeof value === "string" ? value : "";
    if (!isBase64(text)) {
      errors.push({
        code: "parameter_invalid",
        message: "Value must be base64 encoded",
        path,
      });
    }
  }

  if (expectedType === "object") {
    const record = objectRecord(value);
    if (!record || Array.isArray(value)) {
      return errors;
    }
    const required = stringArray(schema.required);
    for (const field of required) {
      if (record[field] === undefined || record[field] === null) {
        errors.push({
          code: "parameter_required",
          message: `Required parameter "${field}" is missing`,
          path: [...path, field],
        });
      }
    }

    const properties = objectRecord(schema.properties) ?? {};
    if (schema.additionalProperties === false) {
      for (const key of Object.keys(record)) {
        if (!(key in properties)) {
          errors.push({
            code: "parameter_unknown",
            message: `Parameter "${key}" is not declared by contract schema`,
            path: [...path, key],
          });
        }
      }
    }

    for (const [key, entry] of Object.entries(record)) {
      const childSchema = objectRecord(properties[key]);
      if (childSchema) {
        errors.push(...validateJsonLikeSchema(childSchema, entry, [...path, key]));
      }
    }
  }

  if (expectedType === "array" && Array.isArray(value)) {
    const itemSchema = objectRecord(schema.items);
    if (itemSchema) {
      value.forEach((entry, index) => {
        errors.push(...validateJsonLikeSchema(itemSchema, entry, [...path, index]));
      });
    }
  }

  return errors;
}

function isEngineResolvedLaunchParameterError(
  command: AgentCommand,
  contract: ExecutorContract,
  error: CommandError,
  engineAvailable: boolean,
): boolean {
  if (!engineAvailable || contract.dispatch.kind !== "direct") return false;
  if (contract.actionKeyword.toLowerCase() !== "wtwpscul") return false;
  if (!stringValue(command.params.targetId ?? command.params.target_id)) return false;
  if (error.path.length !== 1) return false;
  const field = String(error.path[0]).toLowerCase();
  return (error.code === "parameter_required" && field === "location") ||
    (error.code === "parameter_unknown" && (field === "targetid" || field === "target_id"));
}

function flattenNestedParams(params: Record<string, unknown>): Record<string, unknown> {
  const nested = objectRecord(params.params);
  if (!nested) {
    return { ...params };
  }
  const { params: _params, ...rest } = params;
  return {
    ...nested,
    ...rest,
  };
}

function legacyValueForSchema(value: unknown, schema: Record<string, unknown> | undefined): unknown {
  const lavicType = stringValue(schema?.lavicType)?.toLowerCase();
  if (lavicType === "location") {
    return locationToLegacyStrings(value);
  }
  if (lavicType === "waypoints" && Array.isArray(value)) {
    return value.map((entry) => locationToLegacyStrings(entry));
  }
  if (schema?.type === "object") {
    const properties = objectRecord(schema.properties) ?? {};
    const record = objectRecord(value);
    if (!record) return value;
    const result: Record<string, unknown> = {};
    for (const [key, entry] of Object.entries(record)) {
      result[key] = legacyValueForSchema(entry, objectRecord(properties[key]));
    }
    return result;
  }
  if (schema?.type === "array" && Array.isArray(value)) {
    const itemSchema = objectRecord(schema.items);
    return value.map((entry) => legacyValueForSchema(entry, itemSchema));
  }
  return value;
}

function locationToLegacyStrings(value: unknown): string[] {
  if (Array.isArray(value)) {
    return [
      stringifiedNumber(value[0], 0),
      stringifiedNumber(value[1], 0),
      stringifiedNumber(value[2], 0),
      stringifiedNumber(value[3], 0),
      stringifiedNumber(value[4], 0),
    ];
  }
  const record = objectRecord(value) ?? {};
  return [
    stringifiedNumber(record.lon ?? record.lng ?? record.longitude, 0),
    stringifiedNumber(record.lat ?? record.latitude, 0),
    stringifiedNumber(record.hgt ?? record.alt ?? record.height ?? record.altitude, 0),
    stringifiedNumber(record.ref ?? record.referenceFrame ?? record.reference_frame, 0),
    stringifiedNumber(record.simTime ?? record.sim_timestamp ?? record.t, 0),
  ];
}

function schemaPropertyNames(schema: Record<string, unknown>): string[] {
  return Object.keys(objectRecord(schema.properties) ?? {});
}

function withoutUndefined(value: Record<string, unknown>): Record<string, unknown> {
  const result: Record<string, unknown> = {};
  for (const [key, entry] of Object.entries(value)) {
    if (entry !== undefined) {
      result[key] = entry;
    }
  }
  return result;
}

function publicStatus(entry: LedgerEntry): CommandStatus {
  const { events: _events, legacyRequestBody: _legacyRequestBody, ...status } = entry;
  return { ...status };
}

function stateFromEngineBody(body: unknown): CommandState | undefined {
  const record = objectRecord(body);
  if (!record) return undefined;
  const candidates = [
    record.state,
    record.status,
    record.commandState,
    record.axnStatus,
  ];
  for (const candidate of candidates) {
    const state = String(candidate ?? "").toLowerCase();
    if (state === "ok" || state === "accepted" || state === "applied") {
      return "dynamics_accepted";
    }
    if (state in STATE_RANK) {
      return state as CommandState;
    }
  }
  return undefined;
}

function commandIdFromUnknown(input: unknown): string {
  const record = objectRecord(input);
  return stringValue(record?.commandId) ??
    stringValue(record?.command_id) ??
    "unknown-command";
}

function jsonType(value: unknown): string {
  if (Array.isArray(value)) return "array";
  if (value === null) return "null";
  if (typeof value === "number" && Number.isInteger(value)) return "integer";
  return typeof value;
}

function typeMatches(expectedType: string, value: unknown, actualType: string): boolean {
  if (expectedType === actualType) return true;
  if (expectedType === "number" && typeof value === "number") return true;
  if (expectedType === "integer" && typeof value === "number" && Number.isInteger(value)) {
    return true;
  }
  return false;
}

function pathKey(value: PropertyKey): string | number {
  return typeof value === "number" ? value : String(value);
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((entry): entry is string => typeof entry === "string")
    : [];
}

function numberValue(value: unknown): number | undefined {
  return typeof value === "number" && Number.isFinite(value) ? value : undefined;
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function stringifiedNumber(value: unknown, fallback: number): string {
  const parsed = Number(value);
  return String(Number.isFinite(parsed) ? parsed : fallback);
}

function isBase64(value: string): boolean {
  if (value.length === 0 || value.length % 4 !== 0) return false;
  try {
    return Buffer.from(value, "base64").toString("base64").replace(/=+$/, "") ===
      value.replace(/=+$/, "");
  } catch {
    return false;
  }
}
