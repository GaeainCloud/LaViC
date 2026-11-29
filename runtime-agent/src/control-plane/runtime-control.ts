import { z } from "zod";
import { factionRunScopeSchema } from "../runtime/faction-registry.js";

export const commandRuntimeContextSchema = factionRunScopeSchema.extend({
  missionGoalId: z.string().min(1), taskGoalId: z.string().min(1), taskGoalRevision: z.number().int().nonnegative(),
  invocationId: z.string().min(1), ownershipRevision: z.string().min(1),
  expectedEntityRevisions: z.record(z.string(), z.string()), validUntilWallTime: z.string().datetime(),
}).strict();
export type CommandRuntimeContext = z.infer<typeof commandRuntimeContextSchema>;
export const runtimeCapabilitiesSchema = z.object({
  protocolVersion: z.literal(1), factionGuard: z.boolean(), atomicCommandReservation: z.boolean(), persistentCommands: z.boolean(),
  engineBootId: z.string().min(1), battleRunId: z.string().nullable().optional(), recordSig: z.string().nullable().optional(),
  battleValid: z.boolean().optional(), simulationTime: z.number().finite().optional(), cancelSupported: z.boolean(),
});
export type RuntimeCapabilities = z.infer<typeof runtimeCapabilitiesSchema>;
export const runtimeControllerBindingSchema = z.object({ controllerEpoch: z.number().int().positive(), credential: z.string().min(16), runtimeSessionId: z.string().min(1), battleRunId: z.string().min(1) });
export type RuntimeControllerBinding = z.infer<typeof runtimeControllerBindingSchema>;
