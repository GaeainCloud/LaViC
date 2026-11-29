import { z } from "zod";

export const eventEnvelopeSchema = z.object({
  event_id: z.string().min(1),
  session_id: z.string().min(1),
  topic: z.string().min(1),
  timestamp: z.iso.datetime(),
  source: z.string().min(1),
  data: z.unknown(),
});

export type EventEnvelope = z.infer<typeof eventEnvelopeSchema>;
