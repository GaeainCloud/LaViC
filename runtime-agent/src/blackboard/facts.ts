// ---------------------------------------------------------------------------
// MIR-162 §4.1 — Fact envelope
// ---------------------------------------------------------------------------

import { z } from "zod";
import { randomUUID } from "node:crypto";

/** All fact types in the blackboard system */
export const FACT_TYPES = [
  "world.entity",
  "world.tombstone",
  "plan.revision",
  "plan.patch",
  "review.decision",
  "command.intent",
  "command.ack",
  "resource.lock",
  "runtime.event",
  "todo.entry",
  "todo.completed",
  "todo.blocked",
] as const;

export type FactType = (typeof FACT_TYPES)[number];

export type Provenance = {
  agentId?: string;
  commandId?: string;
  snapshotRef?: string;
  baseRevision?: number;
};

export interface BlackboardFact<T = unknown> {
  factId: string;
  factType: FactType;
  region: string;
  key: string;
  revision: number;
  tickId: number;
  simTime: number;
  observedTick?: number;
  lastSeenTick?: number;
  source: "snapshot" | "event" | "slow-agent" | "fast-executor" | "control-plane" | "runtime";
  provenance: Provenance;
  value: T;
  tombstone?: boolean;
}

// --- Concrete fact types ---

export interface WorldEntityFact {
  entityId: string;
  entityType: string;
  region: string; // "platforms" | "targets" | "tracks" | etc.
  displayName?: string;
  data: Record<string, unknown>;
}

export interface TombstoneFact {
  entityId: string;
  entityType: string;
  region: string;
  vanishedAtTick: number;
  previousRevision: number;
}

export interface CommandAckFact {
  commandId: string;
  action: string;
  agentId?: string;
  targetId?: string;
  status: "accepted" | "applied" | "rejected" | "failed" | "suppressed";
  handledBy?: string;
  errors?: Array<Record<string, unknown>>;
}

export interface RuntimeSnapshotFact {
  recordSig: string;
  simTime: number;
  stepFreq: number;
  health: Record<string, unknown>;
}

export interface PlanRevisionFact {
  planId: string;
  planVersion: number;
  goals: Array<{ id: string; state: string; data?: Record<string, unknown> }>;
}

// --- Helpers ---

let factSeq = 0;
export function newFactId(): string {
  return `f_${Date.now()}_${++factSeq}_${randomUUID().slice(0, 8)}`;
}

// --- Zod schemas (for runtime validation) ---

export const provenanceSchema = z.object({
  agentId: z.string().optional(),
  commandId: z.string().optional(),
  snapshotRef: z.string().optional(),
  baseRevision: z.number().int().nonnegative().optional(),
}).passthrough();

export const blackboardFactSchema = z.object({
  factId: z.string().min(1),
  factType: z.enum(FACT_TYPES),
  region: z.string().min(1),
  key: z.string().min(1),
  revision: z.number().int().nonnegative(),
  tickId: z.number().int().nonnegative(),
  simTime: z.number(),
  observedTick: z.number().int().nonnegative().optional(),
  lastSeenTick: z.number().int().nonnegative().optional(),
  source: z.enum(["snapshot", "event", "slow-agent", "fast-executor", "control-plane", "runtime"]),
  provenance: provenanceSchema,
  value: z.unknown(),
  tombstone: z.boolean().optional(),
});
