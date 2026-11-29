import { z } from "zod";
import { createHash } from "node:crypto";
import type { AgentContract } from "../agents/agent-contract.js";
import {
  executorContractSchema,
  type ExecutorCatalogResponse as AgentExecutorCatalogResponse,
  type ExecutorContract,
} from "../control-plane/agent-command.js";
import type { FastExecutor, FastExecutorRegistry } from "./fast-executor.js";
import {
  isEngineResolvedLocationRequirement,
  isEngineResolvedTargetReference,
} from "./lavic-location-params.js";

// ---------------------------------------------------------------------------
// ExecutorCatalogEntry schema
// ---------------------------------------------------------------------------

export const executorCatalogEntrySchema = z.object({
  executorId: z.string().min(1),
  commandExecutorId: z.string().min(1).optional(),
  engineAction: z.string().min(1),
  contractId: z.string().min(1).optional(),
  contractRef: z.string().min(1).optional(),
  contractDigest: z.string().min(1).optional(),
  invocationKind: z.enum([
    "one_shot",
    "repeatable",
    "continuous",
    "stateful",
    "script_only",
  ]).optional(),
  name: z.string().min(1).optional(),
  agentId: z.string().min(1).optional(),
  agentInstanceId: z.string().min(1).optional(),
  agentName: z.string().min(1).optional(),
  agentNameI18n: z.string().min(1).optional(),
  agentType: z.string().min(1).optional(),
  availabilityReason: z.string().nullable().optional(),
  description: z.string().optional(),
  instanceSelector: z.record(z.string(), z.unknown()).default({}),
  paramSchema: z.record(z.string(), z.unknown()),
  availability: z.enum(["available", "temporarily_unavailable", "disabled"]),
  riskLevel: z.enum(["low", "medium", "high"]),
  resourceBindingPolicy: z.enum(["executor_instance", "explicit_resource", "none"]).default("executor_instance"),
  contract: executorContractSchema.optional(),
  catalogSource: z.enum(["agent_api", "runtime_internal", "runtime_fallback"]).optional(),
  catalogEtag: z.string().min(1).optional(),
  cliSchemaVersion: z.string().min(1),
  catalogVersion: z.string().min(1),
  updatedAtTick: z.number().int().nonnegative(),
});

export const executorCatalogResponseSchema = z.object({
  catalogVersion: z.string().min(1),
  generatedAt: z.string().min(1),
  recordSig: z.string().min(1),
  executors: z.array(executorCatalogEntrySchema),
});

export type ExecutorCatalogEntry = z.infer<typeof executorCatalogEntrySchema>;
export type ExecutorCatalogResponse = z.infer<typeof executorCatalogResponseSchema>;

export type ExecutorCatalogHealth = {
  source: "agent_api" | "runtime_fallback" | "uninitialized";
  degraded: boolean;
  reason?: string;
  upstreamVersion?: string;
  etag?: string;
  lastRefreshTick?: number;
  skippedExecutorCount?: number;
  skippedExecutorIds?: string[];
};

// ---------------------------------------------------------------------------
// Param validation result
// ---------------------------------------------------------------------------

export interface ParamValidationError {
  code: string;
  message: string;
  path: string[];
}

export interface ParamValidationResult {
  ok: boolean;
  errors: ParamValidationError[];
}

// ---------------------------------------------------------------------------
// ExecutorCatalogStore
// ---------------------------------------------------------------------------

export class ExecutorCatalogStore {
  #entries: Map<string, ExecutorCatalogEntry> = new Map();
  #contracts: Map<string, ExecutorContract> = new Map();
  #version: string = "uninitialized";
  #health: ExecutorCatalogHealth = {
    source: "uninitialized",
    degraded: false,
  };

  version(): string {
    return this.#version;
  }

  health(): ExecutorCatalogHealth {
    return { ...this.#health };
  }

  isAgentApiCatalog(): boolean {
    return this.#health.source === "agent_api";
  }

  upstreamVersion(): string | undefined {
    return this.#health.upstreamVersion;
  }

  contract(executorId: string): ExecutorContract | undefined {
    const entry = this.#entries.get(executorId);
    return entry?.contract ?? this.#contracts.get(entry?.commandExecutorId ?? executorId);
  }

  all(): ExecutorCatalogEntry[] {
    return Array.from(this.#entries.values());
  }

  get(executorId: string): ExecutorCatalogEntry | undefined {
    return this.#entries.get(executorId);
  }

  getAvailable(executorId: string): ExecutorCatalogEntry | undefined {
    const entry = this.#entries.get(executorId);
    if (!entry || entry.availability !== "available") return undefined;
    return entry;
  }

  filterByPolicy(agentContract: AgentContract): ExecutorCatalogEntry[] {
    const allowed = agentContract.inputPolicy.executorCatalog;
    // If "*" is in the list, allow all
    if (allowed.includes("*")) {
      return this.all().filter((e) => e.availability === "available");
    }
    return this.all().filter(
      (e) => allowed.includes(e.executorId) && e.availability === "available",
    );
  }

  refreshFromControlPlane(
    recordSig: string,
    tickId: number,
  ): ExecutorCatalogEntry[] {
    // Parse and validate the response — for Phase 2 this returns existing entries
    const versionHash = this.#computeVersionHash(tickId);
    this.#version = versionHash;
    return this.all();
  }

  loadFromAgentApi(input: {
    catalog: AgentExecutorCatalogResponse;
    contracts: ExecutorContract[];
    registry?: FastExecutorRegistry;
    tickId: number;
  }): ExecutorCatalogEntry[] {
    for (const contract of input.contracts) {
      const parsed = executorContractSchema.safeParse(contract);
      if (parsed.success) this.#contracts.set(parsed.data.executorId, parsed.data);
    }

    const items = flattenAgentCatalog(input.catalog);
    const entries: ExecutorCatalogEntry[] = [];
    const skippedExecutorIds: string[] = [];
    let agentEntryCount = 0;
    const runtimeExecutors = input.registry?.all().filter((executor) => executor.runtimeBinding) ?? [];

    for (const item of items) {
      const contract = this.#contracts.get(item.executorId);
      if (!contract) {
        skippedExecutorIds.push(item.executorId);
        continue;
      }
      const matches = runtimeExecutors.filter((executor) =>
        runtimeActionMatchesAgentExecutor(executor, item.actionKeyword, contract),
      );
      if (matches.length === 0) {
        entries.push(this.#agentApiEntry(item, contract, input.catalog, input.tickId));
        agentEntryCount += 1;
        continue;
      }
      for (const executor of matches) {
        entries.push(this.#agentApiEntry(
          item,
          contract,
          input.catalog,
          input.tickId,
          executor,
        ));
        agentEntryCount += 1;
      }
    }

    if (items.length > 0 && agentEntryCount === 0) {
      throw new Error(`all executor contracts unavailable: ${skippedExecutorIds.join(", ")}`);
    }

    for (const executor of input.registry?.all() ?? []) {
      if (executor.runtimeBinding) continue;
      entries.push(this.#executorToCatalogEntry(executor, input.tickId, "runtime_internal"));
    }

    this.#entries.clear();
    for (const entry of entries) {
      this.#entries.set(entry.executorId, entry);
    }
    this.#version = input.catalog.catalogVersion;
    this.#health = {
      source: "agent_api",
      degraded: skippedExecutorIds.length > 0,
      ...(skippedExecutorIds.length > 0
        ? { reason: `skipped ${skippedExecutorIds.length} executor(s) with unavailable contracts` }
        : {}),
      upstreamVersion: input.catalog.catalogVersion,
      etag: input.catalog.etag,
      lastRefreshTick: input.tickId,
      skippedExecutorCount: skippedExecutorIds.length,
      skippedExecutorIds,
    };
    return this.all();
  }

  markAgentApiDegraded(reason: string, tickId: number): void {
    if (!this.isAgentApiCatalog()) return;
    this.#health = {
      ...this.#health,
      degraded: true,
      reason,
      lastRefreshTick: tickId,
    };
  }

  refreshFromFastExecutorRegistry(
    registry: FastExecutorRegistry,
    recordSig: string,
    tickId: number,
  ): ExecutorCatalogEntry[] {
    const fastExecutors = registry.all();
    const entries: ExecutorCatalogEntry[] = fastExecutors.map((ex) =>
      this.#executorToCatalogEntry(ex, tickId, "runtime_fallback"),
    );

    this.#entries.clear();
    for (const entry of entries) {
      this.#entries.set(entry.executorId, entry);
    }

    const versionHash = this.#computeVersionHash(tickId);
    this.#version = versionHash;
    this.#health = {
      source: "runtime_fallback",
      degraded: true,
      reason: "Agent executor catalog unavailable; using runtime registry fallback",
      lastRefreshTick: tickId,
    };

    return this.all();
  }

  loadFromResponse(
    response: ExecutorCatalogResponse,
    tickId: number,
  ): ExecutorCatalogEntry[] {
    const parsed = executorCatalogResponseSchema.parse(response);
    this.#entries.clear();
    for (const entry of parsed.executors) {
      const updated = { ...entry, updatedAtTick: tickId };
      this.#entries.set(entry.executorId, updated);
    }
    this.#version = parsed.catalogVersion;
    this.#health = {
      source: "runtime_fallback",
      degraded: false,
      upstreamVersion: parsed.catalogVersion,
      lastRefreshTick: tickId,
    };
    return this.all();
  }

  // -------------------------------------------------------------------------
  // Param validation
  // -------------------------------------------------------------------------

  validateExecutorParams(
    entry: ExecutorCatalogEntry,
    params: Record<string, unknown>,
  ): ParamValidationResult {
    const schema = entry.paramSchema as Record<string, unknown>;
    const errors: ParamValidationError[] = [];

    if (!schema || Object.keys(schema).length === 0) {
      // No schema — accept any params
      return { ok: true, errors: [] };
    }

    // Check required properties
    const required = (schema.required as string[]) ?? [];
    const properties = (schema.properties as Record<string, Record<string, unknown>>) ?? {};

    for (const field of required) {
      if (!(field in params) || params[field] === undefined || params[field] === null) {
        if (isEngineResolvedLocationRequirement({ entry, field, params })) {
          continue;
        }
        errors.push({
          code: "executor_param_required_missing",
          message: `Required parameter "${field}" is missing`,
          path: [field],
        });
      }
    }

    // Check type, enum, minimum, maximum for each provided param
    for (const [key, value] of Object.entries(params)) {
      const propSchema = properties[key];
      if (!propSchema) {
        if (isEngineResolvedTargetReference({ entry, field: key })) {
          continue;
        }
        if (schema.additionalProperties === false) {
          errors.push({
            code: "executor_param_unknown",
            message: `Parameter "${key}" is not declared by the executor contract`,
            path: [key],
          });
        }
        continue;
      }

      // Type check
      if (value !== undefined && value !== null) {
        const expectedType = propSchema.type as string;
        if (expectedType) {
          const actualType = Array.isArray(value) ? "array" : typeof value;
          if (
            expectedType !== actualType &&
            !(expectedType === "number" && actualType === "number") &&
            !(expectedType === "integer" && typeof value === "number" && Number.isInteger(value))
          ) {
            errors.push({
              code: "executor_param_type_error",
              message: `Parameter "${key}" expected type "${expectedType}", got "${actualType}"`,
              path: [key],
            });
            continue;
          }
        }

        // Enum check
        const enumValues = propSchema.enum as unknown[];
        if (enumValues && Array.isArray(enumValues)) {
          if (!enumValues.includes(value)) {
            errors.push({
              code: "executor_param_enum_error",
              message: `Parameter "${key}" must be one of: ${enumValues.join(", ")}`,
              path: [key],
            });
          }
        }

        // Minimum check
        if (typeof value === "number" && propSchema.minimum !== undefined) {
          if (value < (propSchema.minimum as number)) {
            errors.push({
              code: "executor_param_below_minimum",
              message: `Parameter "${key}" must be >= ${propSchema.minimum}, got ${value}`,
              path: [key],
            });
          }
        }

        // Maximum check
        if (typeof value === "number" && propSchema.maximum !== undefined) {
          if (value > (propSchema.maximum as number)) {
            errors.push({
              code: "executor_param_above_maximum",
              message: `Parameter "${key}" must be <= ${propSchema.maximum}, got ${value}`,
              path: [key],
            });
          }
        }

        // Items check for arrays
        if (Array.isArray(value) && propSchema.items) {
          const items = propSchema.items as Record<string, unknown>;
          if (items.type) {
            for (let i = 0; i < value.length; i++) {
              const itemType = Array.isArray(value[i]) ? "array" : typeof value[i];
              if (itemType !== items.type) {
                errors.push({
                  code: "executor_param_item_type_error",
                  message: `Parameter "${key}[${i}]" expected type "${items.type}", got "${itemType}"`,
                  path: [key, String(i)],
                });
              }
            }
          }
        }
      }
    }

    return { ok: errors.length === 0, errors };
  }

  // -------------------------------------------------------------------------
  // Private helpers
  // -------------------------------------------------------------------------

  #executorToCatalogEntry(
    executor: FastExecutor,
    tickId: number,
    catalogSource: "runtime_internal" | "runtime_fallback",
  ): ExecutorCatalogEntry {
    const runtimeBinding = executor.runtimeBinding;
    return executorCatalogEntrySchema.parse({
      executorId: executor.executorId,
      engineAction: runtimeBinding?.actionKeyword ?? "unknown",
      contractId: runtimeBinding
        ? `contract.runtime-action.${executor.executorId}.v1`
        : undefined,
      contractRef: runtimeBinding
        ? `contract.runtime-action.${executor.executorId}.v1`
        : undefined,
      invocationKind: "repeatable",
      description: runtimeBinding?.actionName ?? executor.executorId,
      instanceSelector: runtimeBinding
        ? { instanceId: runtimeBinding.instanceId, instanceLabel: runtimeBinding.instanceLabel }
        : { instanceId: executor.executorId },
      paramSchema: runtimeBinding?.paramsSchema ?? {},
      availability: "available",
      riskLevel: "low",
      resourceBindingPolicy: runtimeBinding ? "executor_instance" : "none",
      catalogSource,
      cliSchemaVersion: "1.0.0",
      catalogVersion: this.#version,
      updatedAtTick: tickId,
    });
  }

  #agentApiEntry(
    item: ReturnType<typeof flattenAgentCatalog>[number],
    contract: ExecutorContract,
    catalog: AgentExecutorCatalogResponse,
    tickId: number,
    runtimeExecutor?: FastExecutor,
  ): ExecutorCatalogEntry {
    const binding = runtimeExecutor?.runtimeBinding;
    const agentId = binding?.instanceId ?? item.agentId ?? contract.agentId;
    const resourceIds = Array.isArray(contract.resourceBinding.resourceIds)
      ? contract.resourceBinding.resourceIds
      : [];
    const enrichedContract = enrichAgentExecutorContract(contract);
    return executorCatalogEntrySchema.parse({
      executorId: runtimeExecutor?.executorId ?? item.executorId,
      commandExecutorId: item.executorId,
      engineAction: contract.actionKeyword,
      contractId: contract.contractId,
      contractRef: item.contractRef,
      contractDigest: contract.contractDigest ?? item.contractDigest,
      invocationKind: contract.invocation.kind,
      name: item.name,
      agentId,
      agentInstanceId: item.agentInstanceId ?? contract.agentInstanceId,
      agentName: item.agentName ?? contract.agentName,
      agentNameI18n: item.agentNameI18n ?? contract.agentNameI18n,
      agentType: item.agentType ?? contract.agentType,
      availabilityReason: item.availability.reason,
      description: item.name,
      instanceSelector: agentId
        ? {
            instanceId: agentId,
            engineAgentId: item.agentId ?? contract.agentId,
            agentInstanceId: item.agentInstanceId ?? contract.agentInstanceId,
            instanceLabel: binding?.instanceLabel ??
              item.agentNameI18n ?? contract.agentNameI18n ??
              item.agentName ?? contract.agentName ?? item.name,
          }
        : {},
      paramSchema: enrichedContract.paramSchema,
      availability: item.availability.available ? "available" : "temporarily_unavailable",
      riskLevel: contract.riskLevel,
      resourceBindingPolicy: agentId
        ? "executor_instance"
        : resourceIds.length > 0
          ? "explicit_resource"
          : "none",
      contract: enrichedContract,
      catalogSource: "agent_api",
      catalogEtag: catalog.etag,
      cliSchemaVersion: "GAEA-823-v1",
      catalogVersion: catalog.catalogVersion,
      updatedAtTick: tickId,
    });
  }

  #computeVersionHash(tickId: number): string {
    const sorted = this.all()
      .map((e) => `${e.executorId}:${e.availability}:${e.riskLevel}`)
      .sort()
      .join("|");
    return createHash("sha256")
      .update(`${tickId}:${sorted}`)
      .digest("hex")
      .substring(0, 16);
  }
}

function flattenAgentCatalog(
  catalog: AgentExecutorCatalogResponse,
): NonNullable<AgentExecutorCatalogResponse["executors"]> {
  if (catalog.executors) return catalog.executors;
  return (catalog.nodes ?? []).flatMap((node) => node.children);
}

function enrichAgentExecutorContract(contract: ExecutorContract): ExecutorContract {
  const requestSchema = enrichAgentParamSchema(contract.requestSchema ?? contract.paramSchema);
  const executionSchema = enrichAgentParamSchema(contract.executionSchema ?? contract.paramSchema);
  const paramSchema = requestSchema;
  if (!requiresSelfDetach(contract)) {
    return { ...contract, paramSchema, requestSchema, executionSchema };
  }
  return {
    ...contract,
    paramSchema,
    requestSchema,
    executionSchema,
    successCriteria: {
      ...contract.successCriteria,
      requiredPlatformEffects: uniqueStrings([
        ...stringArray(contract.successCriteria.requiredPlatformEffects),
        "detached",
      ]),
      effectResourceId: contract.agentId ?? contract.agentInstanceId,
    },
  };
}

function enrichAgentParamSchema(schemaValue: Record<string, unknown>): Record<string, unknown> {
  const schema = { ...schemaValue };
  const properties = objectRecord(schema.properties);
  const vardefs = Array.isArray(schema.vardefs)
    ? schema.vardefs.filter((value): value is Record<string, unknown> => Boolean(objectRecord(value)))
    : [];
  if (!properties || vardefs.length === 0) return schema;

  const nextProperties: Record<string, unknown> = { ...properties };
  for (const vardef of vardefs) {
    const keyword = stringValue(vardef.varKeyword ?? vardef.varSig ?? vardef.name);
    if (!keyword) continue;
    const property = objectRecord(properties[keyword]);
    if (!property) continue;
    const defaultValue = executorParamDefault(vardef.varDefault, property.type);
    if (defaultValue === undefined) continue;

    const nextProperty: Record<string, unknown> = {
      ...property,
      default: property.default ?? defaultValue,
    };
    if (isEntityLocalWaypointReference(keyword)) {
      nextProperty.enum = uniqueValues([
        ...unknownArray(property.enum),
        defaultValue,
      ]);
      nextProperty["x-lavic-binding"] = "entity_local_waypoint_pack";
    }
    nextProperties[keyword] = nextProperty;
  }
  return { ...schema, properties: nextProperties };
}

function requiresSelfDetach(contract: ExecutorContract): boolean {
  if (contract.effects.some((effect) => {
    const type = comparableAction(String(effect.type ?? effect.effect ?? ""));
    const resource = comparableAction(String(effect.resource ?? effect.subject ?? "self"));
    return type.includes("detach") && (!resource || resource === "self");
  })) {
    return true;
  }
  const source = objectRecord(contract.source);
  const action = objectRecord(source?.action);
  const script = Array.isArray(action?.axnScript)
    ? action.axnScript.filter((line): line is string => typeof line === "string")
    : [];
  return script.some((line) => /Agent\._detach\(\s*[^,]+,\s*[^,)]+\s*\)/.test(line));
}

function isEntityLocalWaypointReference(keyword: string): boolean {
  const normalized = comparableAction(keyword);
  return normalized === "launchwpk" ||
    normalized.startsWith("launchwpk") ||
    normalized === "launchroutekeyword";
}

function executorParamDefault(value: unknown, type: unknown): unknown {
  const raw = Array.isArray(value) ? value[0] : value;
  if (raw === undefined || raw === null || raw === "") return undefined;
  const expectedType = String(type ?? "").toLowerCase();
  if (expectedType === "number" || expectedType === "integer") {
    const parsed = Number(raw);
    return Number.isFinite(parsed) ? parsed : undefined;
  }
  if (expectedType === "boolean") {
    if (typeof raw === "boolean") return raw;
    const normalized = String(raw).trim().toLowerCase();
    if (["true", "1", "yes"].includes(normalized)) return true;
    if (["false", "0", "no"].includes(normalized)) return false;
    return undefined;
  }
  return String(raw);
}

function objectRecord(value: unknown): Record<string, unknown> | undefined {
  return value && typeof value === "object" && !Array.isArray(value)
    ? value as Record<string, unknown>
    : undefined;
}

function stringValue(value: unknown): string | undefined {
  return typeof value === "string" && value.trim().length > 0
    ? value.trim()
    : undefined;
}

function stringArray(value: unknown): string[] {
  return Array.isArray(value)
    ? value.filter((item): item is string => typeof item === "string" && item.length > 0)
    : [];
}

function unknownArray(value: unknown): unknown[] {
  return Array.isArray(value) ? value : [];
}

function uniqueStrings(values: string[]): string[] {
  return Array.from(new Set(values));
}

function uniqueValues(values: unknown[]): unknown[] {
  const seen = new Set<string>();
  return values.filter((value) => {
    const key = JSON.stringify(value);
    if (seen.has(key)) return false;
    seen.add(key);
    return true;
  });
}

function runtimeActionMatchesAgentExecutor(
  executor: FastExecutor,
  agentActionKeyword: string,
  contract: ExecutorContract,
): boolean {
  const binding = executor.runtimeBinding;
  const runtimeAgentIds = new Set(
    [binding?.engineAgentId, binding?.agentInstanceId, binding?.instanceId]
      .filter((value): value is string => Boolean(value)),
  );
  const contractAgentIds = [contract.agentId, contract.agentInstanceId]
    .filter((value): value is string => Boolean(value));
  if (
    contractAgentIds.length > 0 &&
    runtimeAgentIds.size > 0 &&
    !contractAgentIds.some((value) => runtimeAgentIds.has(value))
  ) {
    return false;
  }
  const runtimeAction = comparableAction(executor.runtimeBinding?.actionKeyword ?? "");
  const agentAction = comparableAction(agentActionKeyword);
  if (!runtimeAction || !agentAction) return false;
  const runtimeAgentType = comparableAction(executor.runtimeBinding?.agentType ?? "");
  const contractAgentType = comparableAction(contract.agentType ?? contract.dynKeyword ?? "");
  if (
    runtimeAgentType &&
    contractAgentType &&
    !runtimeAgentType.includes(contractAgentType) &&
    !contractAgentType.includes(runtimeAgentType)
  ) {
    return false;
  }
  if (runtimeAction === agentAction) return true;
  return POINT_FLIGHT_ACTIONS.has(runtimeAction) && POINT_FLIGHT_ACTIONS.has(agentAction);
}

const POINT_FLIGHT_ACTIONS = new Set([
  "newheading",
  "pointflight",
  "uavctbrpointflight",
]);

function comparableAction(value: string): string {
  return value.replace(/[^a-zA-Z0-9]/g, "").toLowerCase();
}
