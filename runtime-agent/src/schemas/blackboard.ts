import { z } from "zod";

export const blackboardEntrySchema = z.object({
  key: z.string().min(1),
  value: z.unknown(),
  region: z.string().min(1),
  version: z.number().int().nonnegative(),
  writtenBy: z.string().min(1),
  writtenAtTick: z.number().int().nonnegative(),
  expiresAtTick: z.number().int().nonnegative().optional(),
});

export type BlackboardEntry<T = unknown> = z.infer<
  typeof blackboardEntrySchema
> & {
  value: T;
};
