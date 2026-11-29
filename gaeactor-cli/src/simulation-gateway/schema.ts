import { z } from "zod";

export const PROTOCOL_VERSION = "1.0" as const;
export const REQUIRED_ACTIVE_CAPABILITIES = [
  "strictLiveObservation",
  "factionGuard",
  "controllerEpoch",
  "atomicReservation",
  "durableCommands",
  "authoritativeStatus",
  "retireIfAbsent",
  "eventReplay",
  "settleOrEquivalent",
] as const;

export const gatewayErrorCodeSchema = z.enum([
  "INCOMPATIBLE_PROTOCOL",
  "ACTIVE_UNSUPPORTED",
  "AUTH_DENIED",
  "CONTROL_LOST",
  "ENGINE_EPOCH_CHANGED",
  "STALE_OBSERVATION",
  "SCHEMA_MISMATCH",
  "COMMAND_CONFLICT",
  "COMMAND_NOT_FOUND",
  "DELIVERY_UNKNOWN",
  "EVENT_GAP",
  "UPSTREAM_UNAVAILABLE",
]);

export type GatewayErrorCode = z.infer<typeof gatewayErrorCodeSchema>;

export const bindRequestSchema = z.object({
  protocolVersion: z.literal(PROTOCOL_VERSION),
  sideId: z.string().min(1),
  runFingerprint: z.string().min(1),
  expectedEngineInstanceId: z.string().min(1).optional(),
  mode: z.enum(["readonly", "active"]).default("readonly"),
  factions: z.array(z.record(z.string(), z.unknown())).optional(),
  traceId: z.string().min(1),
}).strict();

export const controlRequestSchema = z.object({
  protocolVersion: z.literal(PROTOCOL_VERSION),
  sideId: z.string().min(1).optional(),
  expectedEpoch: z.number().int().nonnegative().optional(),
  runtimeSessionId: z.string().min(1).optional(),
  factions: z.array(z.record(z.string(), z.unknown())).optional(),
  runFingerprint: z.string().min(1).optional(),
  traceId: z.string().min(1),
}).strict();

/**
 * Platform-neutral provenance that is persisted by runtime-agent before the
 * first network write.  Providers must preserve it when constructing their
 * native command so retire-if-absent can recreate the identical command after
 * either process restarts.
 */
export const commandProvenanceSchema = z.object({
  runFingerprint: z.string().min(1),
  controllerSessionId: z.string().min(1),
  controllerEpoch: z.number().int().positive(),
  missionGoalId: z.string().min(1),
  taskGoalId: z.string().min(1),
  taskGoalRevision: z.number().int().nonnegative(),
  invocationId: z.string().min(1),
  ownershipRevision: z.string().min(1),
  expectedEntityRevisions: z.record(z.string(), z.string()),
  validUntilWallTime: z.string().datetime(),
}).strict();

export const portableCommandSchema = commandProvenanceSchema.extend({
  protocolVersion: z.literal(PROTOCOL_VERSION),
  sideId: z.string().min(1),
  commandId: z.string().min(1),
  actorId: z.string().min(1),
  targetId: z.string().min(1).optional(),
  actionId: z.string().min(1),
  contractId: z.string().min(1),
  contractDigest: z.string().min(1),
  params: z.record(z.string(), z.unknown()),
  approval: z.record(z.string(), z.unknown()).optional(),
  traceId: z.string().min(1),
}).strict();

export const actionCheckSchema = portableCommandSchema.extend({
  observationVersion: z.string().min(1),
  contextRef: z.string().min(1),
}).strict();

export const commandRequestSchema = actionCheckSchema.extend({
  engineInstanceId: z.string().min(1),
  deadlineSimTime: z.number().finite(),
}).strict();

export const commandOperationSchema = z.object({
  protocolVersion: z.literal(PROTOCOL_VERSION),
  sideId: z.string().min(1),
  controllerEpoch: z.number().int().positive(),
  traceId: z.string().min(1),
  evidenceRefs: z.array(z.string().min(1)).optional(),
  command: portableCommandSchema.optional(),
}).strict();

export class GatewayError extends Error {
  constructor(
    readonly code: GatewayErrorCode,
    message: string,
    readonly status: number,
    readonly retryable: boolean,
    readonly nextStep: string,
    readonly field?: string,
    readonly commandId?: string,
  ) {
    super(message);
  }
}
