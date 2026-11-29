import { z } from "zod";

export const commandNames = [
  "environment.query.overview",
  "environment.patch.apply.weather",
  "environment.query.collision",
  "world.entity.query.loaded",
  "world.entity.query.runtime",
  "world.entity.command.action",
  "simulation.runtime.speed.set",
  "events.query.page",
] as const;

export const commandNameSchema = z.enum(commandNames);

export const actorSchema = z.object({
  actor_id: z.string().min(1),
  actor_type: z.enum(["human", "agent", "service", "script"]),
  roles: z.array(z.string().min(1)).min(1),
  scopes: z.array(z.string().min(1)).default([]),
  source_adapter: z.string().min(1),
});

export const commandTimingSchema = z
  .object({
    submitted_at: z.iso.datetime().optional(),
    apply_mode: z.literal("immediate").default("immediate"),
  })
  .default({ apply_mode: "immediate" });

export const commandExecutionSchema = z.object({
  dry_run: z.boolean(),
  idempotency_key: z.string().min(1).optional(),
  priority: z.enum(["low", "normal", "high"]).default("normal"),
});

export const environmentOverviewPayloadSchema = z.object({}).strict();

export const environmentPatchWeatherPayloadSchema = z.object({
  area_id: z.string().min(1),
  model: z.record(z.string(), z.unknown()),
});

export const environmentCollisionPayloadSchema = z.object({
  objects: z.array(z.unknown()).default([]),
  options: z.record(z.string(), z.unknown()).default({}),
});

export const worldEntityQueryLoadedPayloadSchema = z.object({}).strict();

export const worldEntityQueryRuntimePayloadSchema = z.object({
  entity_ids: z
    .array(z.union([z.string().min(1), z.number().int().nonnegative()]))
    .min(1),
});

export const worldEntityCommandActionPayloadSchema = z.object({
  agent_id: z.string().min(1).optional(),
  entity_ids: z
    .array(z.union([z.string().min(1), z.number().int().nonnegative()]))
    .min(1)
    .optional(),
  action: z.string().min(1),
  params: z.record(z.string(), z.unknown()).default({}),
  recordSig: z.string().min(1).optional(),
  patternId: z.string().min(1).optional(),
});

export const simulationRuntimeSpeedSetPayloadSchema = z.object({
  speed: z.number().nonnegative(),
});

export const eventsQueryPagePayloadSchema = z.object({
  page: z.number().int().min(1),
  page_size: z.number().int().min(1).max(100),
  filters: z.record(z.string(), z.unknown()).default({}),
});

export const commandPayloadSchemas = {
  "environment.query.overview": environmentOverviewPayloadSchema,
  "environment.patch.apply.weather": environmentPatchWeatherPayloadSchema,
  "environment.query.collision": environmentCollisionPayloadSchema,
  "world.entity.query.loaded": worldEntityQueryLoadedPayloadSchema,
  "world.entity.query.runtime": worldEntityQueryRuntimePayloadSchema,
  "world.entity.command.action": worldEntityCommandActionPayloadSchema,
  "simulation.runtime.speed.set": simulationRuntimeSpeedSetPayloadSchema,
  "events.query.page": eventsQueryPagePayloadSchema,
} as const;

export const commandEnvelopeBaseSchema = z.object({
  command_id: z.string().min(1),
  session_id: z.string().min(1),
  actor: actorSchema,
  name: commandNameSchema,
  version: z.literal("v1"),
  timing: commandTimingSchema,
  execution: commandExecutionSchema,
  payload: z.unknown(),
});

export type CommandName = z.infer<typeof commandNameSchema>;
export type Actor = z.infer<typeof actorSchema>;
export type CommandEnvelopeBase = z.infer<typeof commandEnvelopeBaseSchema>;
export type CommandPayloadMap = {
  [K in CommandName]: z.infer<(typeof commandPayloadSchemas)[K]>;
};
export type ValidatedCommandEnvelope<K extends CommandName = CommandName> =
  Omit<CommandEnvelopeBase, "name" | "payload"> & {
    name: K;
    payload: CommandPayloadMap[K];
  };
